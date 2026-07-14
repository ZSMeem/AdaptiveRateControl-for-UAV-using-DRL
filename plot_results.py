"""
Generate analysis plots for a RateRL result folder.

Automatically detects train vs eval from config.json and uses the
appropriate layout for each.

Usage:
    python3 plot_results.py <result_folder>

Example:
    python3 plot_results.py results/t20260710174141
    python3 plot_results.py results/e20260714165428
"""

import argparse
import csv
import json
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.gridspec as gridspec
import numpy as np


# ── data loaders ───────────────────────────────────────────────────────────────

MIN_EP_ROWS = 10  # episodes shorter than this are considered incomplete


def _split_episodes(path, value_fn):
    """Generic episode splitter. value_fn(row) -> value to store per row."""
    episodes, current = [], []
    with open(path) as f:
        for row in csv.reader(f, delimiter=";"):
            if row[0] == "SimTime":
                if current:
                    episodes.append(current)
                current = []
            else:
                current.append((float(row[0]), value_fn(row)))
    if current:
        episodes.append(current)
    complete = [ep for ep in episodes if len(ep) >= MIN_EP_ROWS]
    n_dropped = len(episodes) - len(complete)
    if n_dropped:
        print(f"  Dropped {n_dropped} incomplete episode(s) "
              f"(< {MIN_EP_ROWS} rows) from {os.path.basename(path)}")
    return complete


def load_throughput(path):
    return _split_episodes(path, lambda row: float(row[2]))  # node-1 = rx


def load_distances(path):
    return _split_episodes(path, lambda row: float(row[1]))


def detect_sim_type(folder):
    """Detect train vs eval from the folder name prefix (e/t) set by run.sh.
    Falls back to config.json if the folder name gives no clear signal."""
    name = os.path.basename(folder)
    if name.startswith("e"):
        return "eval"
    if name.startswith("t"):
        return "train"
    cfg_path = os.path.join(folder, "config.json")
    if os.path.exists(cfg_path):
        with open(cfg_path) as f:
            cfg = json.load(f)
        return cfg.get("ns3Sim", {}).get("configSim", {}).get("simType", "train")
    return "train"


def episode_stats(episodes):
    means, stds, maxs = [], [], []
    for ep in episodes:
        vals = [rx for t, rx in ep if t >= 2]
        means.append(np.mean(vals) if vals else 0.0)
        stds.append(np.std(vals)   if vals else 0.0)
        maxs.append(np.max(vals)   if vals else 0.0)
    return np.array(means), np.array(stds), np.array(maxs)


# ── shared plot functions ──────────────────────────────────────────────────────

_LS = dict(linewidth=1.4)
_FL = dict(alpha=0.18)


def plot_episode_timeline(episodes, ax, ep_idx=-1):
    ep    = episodes[ep_idx]
    num   = len(episodes) + ep_idx + 1 if ep_idx < 0 else ep_idx + 1
    label = f"Episode {num}"
    ts    = [t  for t, _ in ep]
    rxs   = [rx for _, rx in ep]
    ax.plot(ts, rxs, color="#2ca02c", **_LS, label=label)
    mean = np.mean([r for t, r in ep if t >= 2])
    ax.axhline(mean, color="#d62728", linestyle="--",
               linewidth=1.2, label=f"Mean {mean:.1f} Mbps")
    ax.set_xlabel("Simulation time (s)")
    ax.set_ylabel("Throughput (Mbps)")
    ax.set_title(f"Throughput Timeline – {label}")
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)


def plot_tput_vs_distance(dist_episodes, tput_episodes, ax):
    tput_vals, dist_vals = [], []
    for tep, dep in zip(tput_episodes, dist_episodes):
        dmap = {int(t): d for t, d in dep}
        for t, rx in tep:
            if t >= 2 and int(t) in dmap:
                tput_vals.append(rx)
                dist_vals.append(dmap[int(t)])
    if not dist_vals:
        ax.text(0.5, 0.5, "No matching data", ha="center", va="center",
                transform=ax.transAxes)
        return
    bins   = np.linspace(0, max(dist_vals) + 1, 20)
    labels = 0.5 * (bins[:-1] + bins[1:])
    means, stds = [], []
    for lo, hi in zip(bins[:-1], bins[1:]):
        vals = [v for v, d in zip(tput_vals, dist_vals) if lo <= d < hi]
        means.append(np.mean(vals) if vals else np.nan)
        stds.append(np.std(vals)   if vals else np.nan)
    ax.bar(labels, means, width=(bins[1] - bins[0]) * 0.8,
           color="#ff7f0e", alpha=0.7, label="Mean throughput")
    ax.errorbar(labels, means, yerr=stds, fmt="none",
                ecolor="black", capsize=3, linewidth=1)
    ax.scatter(dist_vals, tput_vals, alpha=0.04, s=4,
               color="#1f77b4", zorder=0, label="Samples")
    ax.set_xlabel("Node distance (m)")
    ax.set_ylabel("Throughput (Mbps)")
    ax.set_title("Throughput vs Distance")
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)


def plot_cdf(episodes, ax):
    all_vals = sorted(rx for ep in episodes for t, rx in ep if t >= 2)
    n   = len(all_vals)
    cdf = np.arange(1, n + 1) / n
    ax.plot(all_vals, cdf, color="#9467bd", **_LS)
    for pct in (25, 50, 75, 90):
        v = np.percentile(all_vals, pct)
        ax.axvline(v, linestyle=":", linewidth=1, color="gray")
        ax.text(v + 0.1, pct / 100, f"P{pct}={v:.1f}", fontsize=7, va="center")
    ax.set_xlabel("Throughput (Mbps)")
    ax.set_ylabel("CDF")
    ax.set_title("Throughput CDF (all episodes, t≥2 s)")
    ax.set_ylim(0, 1)
    ax.grid(True, alpha=0.3)


def plot_distance_timeline(dist_episodes, ax, ep_idx=-1):
    ep  = dist_episodes[ep_idx]
    num = len(dist_episodes) + ep_idx + 1 if ep_idx < 0 else ep_idx + 1
    ts  = [t for t, _ in ep]
    ds  = [d for _, d in ep]
    ax.plot(ts, ds, color="#17becf", **_LS)
    ax.set_xlabel("Simulation time (s)")
    ax.set_ylabel("Distance (m)")
    ax.set_title(f"Node Distance over Time – Episode {num}")
    ax.grid(True, alpha=0.3)


# ── train-only plots ───────────────────────────────────────────────────────────

def plot_learning_curve(episodes, ax):
    means, stds, _ = episode_stats(episodes)
    x = np.arange(1, len(means) + 1)
    ax.plot(x, means, color="#1f77b4", label="Mean throughput", **_LS)
    ax.fill_between(x, means - stds, means + stds,
                    color="#1f77b4", label="±1 std", **_FL)
    w = max(5, len(means) // 10)
    if len(means) >= w:
        trend = np.convolve(means, np.ones(w) / w, mode="valid")
        ax.plot(np.arange(w, len(means) + 1), trend,
                color="#d62728", linewidth=2, linestyle="--",
                label=f"Rolling mean (w={w})")
    ax.set_xlabel("Episode")
    ax.set_ylabel("Throughput (Mbps)")
    ax.set_title("Learning Curve – Mean Episode Throughput")
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)


def plot_max_tput(episodes, ax):
    _, _, maxs = episode_stats(episodes)
    x = np.arange(1, len(maxs) + 1)
    ax.plot(x, maxs, color="#8c564b", **_LS, label="Episode max")
    w = max(5, len(maxs) // 10)
    if len(maxs) >= w:
        trend = np.convolve(maxs, np.ones(w) / w, mode="valid")
        ax.plot(np.arange(w, len(maxs) + 1), trend,
                color="#e377c2", linewidth=2, linestyle="--",
                label=f"Rolling mean (w={w})")
    ax.set_xlabel("Episode")
    ax.set_ylabel("Max Throughput (Mbps)")
    ax.set_title("Per-Episode Peak Throughput")
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)


# ── eval-only plots ────────────────────────────────────────────────────────────

def plot_all_episode_timelines(episodes, ax):
    """Overlay all eval episodes on one axis to show consistency."""
    all_vals = []
    colors = plt.cm.viridis(np.linspace(0.2, 0.85, len(episodes)))
    for i, (ep, col) in enumerate(zip(episodes, colors)):
        ts  = [t  for t, _ in ep]
        rxs = [rx for _, rx in ep]
        ax.plot(ts, rxs, color=col, linewidth=1.0, alpha=0.8,
                label=f"Ep {i+1}")
        all_vals.extend(rx for t, rx in ep if t >= 2)
    overall_mean = np.mean(all_vals) if all_vals else 0
    ax.axhline(overall_mean, color="#d62728", linestyle="--",
               linewidth=1.5, label=f"Overall mean {overall_mean:.1f} Mbps")
    ax.set_xlabel("Simulation time (s)")
    ax.set_ylabel("Throughput (Mbps)")
    n = len(episodes)
    ax.set_title(f"Throughput Timeline – {'All ' + str(n) + ' Eval Episodes' if n > 1 else 'Eval Episode 1'}")
    if n <= 10:
        ax.legend(fontsize=7, ncol=min(n, 5))
    ax.grid(True, alpha=0.3)


def plot_summary_stats(episodes, ax):
    """Text box of key statistics for the eval run."""
    all_vals = [rx for ep in episodes for t, rx in ep if t >= 2]
    if not all_vals:
        ax.text(0.5, 0.5, "No data", ha="center", va="center",
                transform=ax.transAxes)
        return

    stats = {
        "Episodes"  : len(episodes),
        "Samples"   : len(all_vals),
        "Mean"      : f"{np.mean(all_vals):.2f} Mbps",
        "Std dev"   : f"{np.std(all_vals):.2f} Mbps",
        "Min"       : f"{np.min(all_vals):.2f} Mbps",
        "P25"       : f"{np.percentile(all_vals, 25):.2f} Mbps",
        "Median"    : f"{np.percentile(all_vals, 50):.2f} Mbps",
        "P75"       : f"{np.percentile(all_vals, 75):.2f} Mbps",
        "P90"       : f"{np.percentile(all_vals, 90):.2f} Mbps",
        "Max"       : f"{np.max(all_vals):.2f} Mbps",
    }

    ax.axis("off")
    ax.set_title("Summary Statistics", fontsize=10, fontweight="bold", pad=10)

    col_labels = ["Metric", "Value"]
    table_data = list(stats.items())
    table = ax.table(
        cellText=table_data,
        colLabels=col_labels,
        loc="center",
        cellLoc="center",
    )
    table.auto_set_font_size(False)
    table.set_fontsize(10)
    table.scale(1.2, 1.8)

    # Style header row
    for j in range(2):
        table[0, j].set_facecolor("#2c7bb6")
        table[0, j].set_text_props(color="white", fontweight="bold")
    # Alternate row shading
    for i in range(1, len(table_data) + 1):
        color = "#f0f4f8" if i % 2 == 0 else "white"
        for j in range(2):
            table[i, j].set_facecolor(color)


# ── figure builders ────────────────────────────────────────────────────────────

def build_train_figure(episodes, dist_episodes, folder_name):
    fig = plt.figure(figsize=(16, 14))
    fig.suptitle(f"RateRL Training Analysis\n{folder_name}",
                 fontsize=13, fontweight="bold", y=0.99)
    gs = gridspec.GridSpec(3, 2, figure=fig, hspace=0.42, wspace=0.32)

    plot_learning_curve(episodes,                   fig.add_subplot(gs[0, :]))
    plot_episode_timeline(episodes,                 fig.add_subplot(gs[1, 0]))
    plot_max_tput(episodes,                         fig.add_subplot(gs[1, 1]))
    plot_tput_vs_distance(dist_episodes, episodes,  fig.add_subplot(gs[2, 0]))
    plot_cdf(episodes,                              fig.add_subplot(gs[2, 1]))
    return fig


def build_eval_figure(episodes, dist_episodes, folder_name):
    fig = plt.figure(figsize=(16, 14))
    fig.suptitle(f"RateRL Evaluation Analysis\n{folder_name}",
                 fontsize=13, fontweight="bold", y=0.99)
    gs = gridspec.GridSpec(3, 2, figure=fig, hspace=0.42, wspace=0.32)

    plot_all_episode_timelines(episodes,            fig.add_subplot(gs[0, 0]))
    plot_tput_vs_distance(dist_episodes, episodes,  fig.add_subplot(gs[0, 1]))
    plot_cdf(episodes,                              fig.add_subplot(gs[1, 0]))
    plot_summary_stats(episodes,                    fig.add_subplot(gs[1, 1]))
    return fig


# ── main ───────────────────────────────────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser(
        description="Plot RateRL simulation results from a result folder.")
    parser.add_argument("result_folder",
                        help="Path to the result folder (contains throughput.csv etc.)")
    args = parser.parse_args()

    folder = os.path.abspath(args.result_folder)
    if not os.path.isdir(folder):
        print(f"Error: '{folder}' is not a directory.", file=sys.stderr)
        sys.exit(1)

    tp_path   = os.path.join(folder, "throughput.csv")
    dist_path = os.path.join(folder, "distances.csv")

    if not os.path.exists(tp_path):
        print(f"Error: required file not found: {tp_path}", file=sys.stderr)
        sys.exit(1)

    sim_type = detect_sim_type(folder)
    print(f"Result folder : {folder}")
    print(f"Sim type      : {sim_type}")
    print("Loading data…")

    episodes      = load_throughput(tp_path)
    dist_episodes = load_distances(dist_path) if os.path.exists(dist_path) else []
    print(f"  Complete episodes (throughput) : {len(episodes)}")
    print(f"  Complete episodes (distances)  : {len(dist_episodes)}")

    n = min(len(episodes), len(dist_episodes)) if dist_episodes else len(episodes)
    episodes      = episodes[:n]
    dist_episodes = dist_episodes[:n]

    folder_name = os.path.basename(folder)
    if sim_type == "eval":
        fig = build_eval_figure(episodes, dist_episodes, folder_name)
    else:
        fig = build_train_figure(episodes, dist_episodes, folder_name)

    out = os.path.join(folder, "analysis.png")
    fig.savefig(out, dpi=150, bbox_inches="tight")
    print(f"Saved → {out}")

    if dist_episodes:
        fig2, ax2 = plt.subplots(figsize=(8, 4))
        plot_distance_timeline(dist_episodes, ax2)
        fig2.tight_layout()
        out2 = os.path.join(folder, "distance_timeline.png")
        fig2.savefig(out2, dpi=150, bbox_inches="tight")
        print(f"Saved → {out2}")

    plt.close("all")
    print("Done.")


if __name__ == "__main__":
    main()
