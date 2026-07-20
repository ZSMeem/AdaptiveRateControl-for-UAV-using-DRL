"""
compare_dara.py — Reproduce DARA paper Figure 4-style comparison plots.

Loads throughput data for DARA, Minstrel HT (MIN), and Ideal (ID) from their
respective result folders and produces:
  1. CDF plot (Figure 4 equivalent)
  2. Throughput timeline of last episode per algorithm
  3. Summary table of average throughputs

Usage:
    python3 compare_dara.py [--dara <path>] [--min <path>] [--id <path>]
                            [--out <output.png>]

Defaults point to the DARA_Reproduction eval folders:
    --dara  results/DARA_Reproduction/eval_dara
    --min   results/DARA_Reproduction/eval_min
    --id    results/DARA_Reproduction/eval_id

All three should contain multi-episode throughput.csv files produced by
running each algorithm in evaluation mode (no exploration).
"""

import argparse
import csv
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.gridspec as gridspec
import numpy as np


# ── data loading ───────────────────────────────────────────────────────────────

MIN_EP_ROWS = 5  # drop episodes shorter than this


def load_throughput(path):
    """Return list of episodes; each episode is a list of (simtime, rx_mbps)."""
    tp_file = os.path.join(path, "throughput.csv")
    if not os.path.exists(tp_file):
        print(f"  WARNING: {tp_file} not found — skipping.", file=sys.stderr)
        return []

    episodes, current = [], []
    with open(tp_file) as f:
        for row in csv.reader(f, delimiter=";"):
            if row[0] == "SimTime":
                if current:
                    episodes.append(current)
                current = []
            else:
                try:
                    t, rx = float(row[0]), float(row[2])
                    current.append((t, rx))
                except (IndexError, ValueError):
                    pass
    if current:
        episodes.append(current)

    complete = [ep for ep in episodes if len(ep) >= MIN_EP_ROWS]
    dropped = len(episodes) - len(complete)
    if dropped:
        print(f"  Dropped {dropped} incomplete episode(s) from {path}")
    return complete


def flat_values(episodes, t_min=2.0):
    """Return all throughput values (t >= t_min) across all episodes."""
    return [rx for ep in episodes for t, rx in ep if t >= t_min]


# ── plot helpers ───────────────────────────────────────────────────────────────

COLORS = {
    "DARA": "#1f77b4",   # blue  (matches paper)
    "MIN":  "#ff7f0e",   # orange
    "ID":   "#2ca02c",   # green
}
LABELS = {"DARA": "DARA", "MIN": "Minstrel HT", "ID": "Ideal"}


def plot_cdf(datasets, ax, scenario_label):
    """CDF of throughput across all episodes (replicates paper Figure 4)."""
    for key, vals in datasets.items():
        if not vals:
            continue
        sorted_v = np.sort(vals)
        cdf = np.arange(1, len(sorted_v) + 1) / len(sorted_v)
        ax.plot(sorted_v, cdf,
                color=COLORS[key], linewidth=1.8,
                label=f"{LABELS[key]}  (mean={np.mean(vals):.1f} Mb/s)")

    ax.set_xlabel("Throughput (Mbit/s)", fontsize=11)
    ax.set_ylabel("CDF", fontsize=11)
    ax.set_title(f"CDF of UDP Throughput — {scenario_label}", fontsize=11)
    ax.set_ylim(0, 1)
    ax.legend(fontsize=9)
    ax.grid(True, alpha=0.3)


def plot_timelines(episode_sets, ax):
    """Throughput timeline of the last episode for each algorithm."""
    for key, episodes in episode_sets.items():
        if not episodes:
            continue
        ep = episodes[-1]
        ts  = [t  for t, _ in ep]
        rxs = [rx for _, rx in ep]
        ax.plot(ts, rxs, color=COLORS[key], linewidth=1.4,
                label=LABELS[key], alpha=0.85)

    ax.set_xlabel("Simulation time (s)", fontsize=11)
    ax.set_ylabel("Throughput (Mbit/s)", fontsize=11)
    ax.set_title("Throughput Timeline — Last Episode", fontsize=11)
    ax.legend(fontsize=9)
    ax.grid(True, alpha=0.3)


def plot_summary_table(datasets, ax):
    """Text table of key statistics for each algorithm."""
    ax.axis("off")
    ax.set_title("Average Throughput Summary", fontsize=11, fontweight="bold", pad=8)

    rows = []
    for key in ("DARA", "MIN", "ID"):
        vals = datasets.get(key, [])
        if not vals:
            rows.append([LABELS[key], "—", "—", "—", "—"])
            continue
        rows.append([
            LABELS[key],
            f"{np.mean(vals):.2f}",
            f"{np.std(vals):.2f}",
            f"{np.percentile(vals, 50):.2f}",
            f"{np.percentile(vals, 90):.2f}",
        ])

    col_labels = ["Algorithm", "Mean (Mb/s)", "Std (Mb/s)", "P50 (Mb/s)", "P90 (Mb/s)"]
    table = ax.table(
        cellText=rows,
        colLabels=col_labels,
        loc="center",
        cellLoc="center",
    )
    table.auto_set_font_size(False)
    table.set_fontsize(10)
    table.scale(1.0, 2.2)

    header_color = "#2c7bb6"
    alg_colors = {"DARA": "#d0e4f7", "MIN": "#ffe5cc", "ID": "#d5f0d5"}
    for j in range(len(col_labels)):
        table[0, j].set_facecolor(header_color)
        table[0, j].set_text_props(color="white", fontweight="bold")
    for i, key in enumerate(("DARA", "MIN", "ID"), start=1):
        color = alg_colors.get(key, "white")
        for j in range(len(col_labels)):
            table[i, j].set_facecolor(color)


def plot_bar_comparison(datasets, ax):
    """Bar chart of mean throughput per algorithm."""
    keys = [k for k in ("DARA", "MIN", "ID") if datasets.get(k)]
    means = [np.mean(datasets[k]) for k in keys]
    stds  = [np.std(datasets[k])  for k in keys]
    colors = [COLORS[k] for k in keys]
    x = np.arange(len(keys))

    bars = ax.bar(x, means, yerr=stds, color=colors, alpha=0.85,
                  capsize=6, width=0.5, error_kw={"linewidth": 1.5})

    for bar, m in zip(bars, means):
        ax.text(bar.get_x() + bar.get_width() / 2, bar.get_height() + 0.3,
                f"{m:.1f}", ha="center", va="bottom", fontsize=10, fontweight="bold")

    ax.set_xticks(x)
    ax.set_xticklabels([LABELS[k] for k in keys], fontsize=10)
    ax.set_ylabel("Mean Throughput (Mbit/s)", fontsize=11)
    ax.set_title("Average Throughput Comparison", fontsize=11)
    ax.grid(True, alpha=0.3, axis="y")


# ── main ───────────────────────────────────────────────────────────────────────

def main():
    base = os.path.dirname(os.path.abspath(__file__))
    parser = argparse.ArgumentParser(description="DARA vs MIN vs ID comparison plots")
    parser.add_argument("--dara", default=os.path.join(base, "results/DARA_Reproduction/eval_dara"),
                        help="Path to DARA eval result folder")
    parser.add_argument("--min",  default=os.path.join(base, "results/DARA_Reproduction/eval_min"),
                        help="Path to Minstrel HT eval result folder")
    parser.add_argument("--id",   default=os.path.join(base, "results/DARA_Reproduction/eval_id"),
                        help="Path to Ideal RA eval result folder")
    parser.add_argument("--out",  default=os.path.join(base, "results/DARA_Reproduction/comparison.png"),
                        help="Output PNG path")
    parser.add_argument("--scenario", default="random",
                        choices=["random", "moveaway"],
                        help="Which scenario: random (Figure 4) or moveaway (Figure 3)")
    args = parser.parse_args()

    print("Loading data...")
    dara_eps = load_throughput(args.dara)
    min_eps  = load_throughput(args.min)
    id_eps   = load_throughput(args.id)

    print(f"  DARA : {len(dara_eps)} episodes")
    print(f"  MIN  : {len(min_eps)} episodes")
    print(f"  ID   : {len(id_eps)} episodes")

    datasets = {
        "DARA": flat_values(dara_eps),
        "MIN":  flat_values(min_eps),
        "ID":   flat_values(id_eps),
    }

    # Print text summary
    print("\n── Throughput Summary ──────────────────────────")
    for key in ("DARA", "MIN", "ID"):
        vals = datasets[key]
        if vals:
            ref = datasets.get("DARA", [])
            diff = ""
            if key != "DARA" and ref:
                pct = (np.mean(vals) - np.mean(ref)) / np.mean(ref) * 100
                diff = f"  ({pct:+.1f}% vs DARA)"
            print(f"  {LABELS[key]:12s}: mean={np.mean(vals):.2f} Mb/s  "
                  f"std={np.std(vals):.2f}  p50={np.percentile(vals,50):.2f}  "
                  f"p90={np.percentile(vals,90):.2f}{diff}")
        else:
            print(f"  {LABELS[key]:12s}: no data")

    episode_sets = {"DARA": dara_eps, "MIN": min_eps, "ID": id_eps}

    SCENARIO_LABELS = {
        "random":   ("Random Channel Scenario", "Figure 4"),
        "moveaway": ("Moveaway Scenario",        "Figure 3"),
    }
    scenario_label, fig_ref = SCENARIO_LABELS[args.scenario]

    # Build figure
    fig = plt.figure(figsize=(16, 12))
    fig.suptitle(f"DARA vs Minstrel HT vs Ideal — {scenario_label}\n"
                 f"(Reproduction of DARA Paper {fig_ref})",
                 fontsize=13, fontweight="bold", y=0.99)
    gs = gridspec.GridSpec(2, 2, figure=fig, hspace=0.42, wspace=0.32)

    plot_cdf(datasets,               fig.add_subplot(gs[0, :]), scenario_label)   # full-width top
    plot_timelines(episode_sets,     fig.add_subplot(gs[1, 0]))
    plot_bar_comparison(datasets,    fig.add_subplot(gs[1, 1]))

    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    fig.savefig(args.out, dpi=150, bbox_inches="tight")
    print(f"\nSaved → {args.out}")
    plt.close("all")


if __name__ == "__main__":
    main()