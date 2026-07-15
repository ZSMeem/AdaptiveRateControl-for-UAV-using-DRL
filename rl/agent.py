# -*- coding: utf-8 -*-
'''
Copyright (C) 2023, INESC TEC
This file is part of RateRL https://gitlab.inesctec.pt/pub/ctm-win/raterl.

RateRL is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

RateRL is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with RateRL.  If not, see <http://www.gnu.org/licenses/>.
'''
from __future__ import absolute_import, division, print_function

import os
os.environ['TF_CPP_MIN_LOG_LEVEL']='3'

from ns3gym import ns3env
import coloredlogs
from tf_agents.train.utils import train_utils
from tf_agents.replay_buffers import tf_uniform_replay_buffer
from tf_agents.trajectories import trajectory
from tf_agents.utils import common
from tf_agents.networks import q_network
from tf_agents.environments import tf_py_environment
from tf_agents.environments import suite_gym
from tf_agents.agents.dqn import dqn_agent
import tensorflow as tf
import logging
import subprocess
import sys

def train_policy(agent_configs, env, ns3_gym_env, policy, buffer, dataset, agent):

    hyperparams = agent_configs['hyperParameters']
    iterator = iter(dataset)
    agent.train = common.function(agent.train)
    agent.train_step_counter.assign(0)
    cont = 0
    step = 0
    for i in range(hyperparams['numTrainEpisodes']):
        ns3_gym_env.simSeed=ns3_gym_env.simSeed+1        
        logging.info("Starting Episode %i, using seed %i" % (i,ns3_gym_env.simSeed))
        env = tf_py_environment.TFPyEnvironment(suite_gym.wrap_env(ns3_gym_env))

        time_step = env.reset()
        while not time_step.is_last():
            time_step = env.current_time_step()
            action_step = policy.action(time_step)
            obs = time_step.observation.numpy()[0]  # [snr, loss, mcs, dist]
            logging.info("Action: %i | Obs: [snr=%.2f loss=%.2f mcs=%.2f dist=%.2f] | Reward: %.2f" % (action_step.action.numpy()[0], obs[0], obs[1], obs[2], obs[3], time_step.reward.numpy()[0]))
            next_time_step = env.step(action_step.action)
            traj = trajectory.from_transition(
                time_step, action_step, next_time_step)
            buffer.add_batch(traj)
            step = agent.train_step_counter.numpy()
            if cont == 100:
                experience, unused_info = next(iterator)
                step = agent.train_step_counter.numpy()
                train_loss = agent.train(experience).loss
            elif cont < 100:
                cont = cont+1
    return step

def eval_policy(agent_configs, environment, policy, path, dara):
    original_stdout = sys.stdout
    hyperparams=agent_configs['hyperParameters']
    n_steps = 0
    total_return = 0.0
    max_rate = 65
    for _ in range(hyperparams['numEvalEpisodes']):
        time_step = environment.reset()
        episode_return = 0.0
        rep = 0

        while not time_step.is_last():
            rep = rep+1
            action_step = policy.action(time_step)
            time_step = environment.step(action_step.action)
            episode_return += time_step.reward
            n_steps = n_steps+1
            if (rep == 5 and agent_configs['actionDebug']):
                print("The action was: " + str(action_step.action.numpy()[0]))
                print("The Observation was: " +
                      str(time_step.observation.numpy()[0]))  # all 4 dims
                print("The reward was: " + str(time_step.reward.numpy()[0]))
                rep = 0
            if agent_configs['logSteps']:
                obs = time_step.observation.numpy()[0]  # shape (4,): [snr, loss, mcs, dist]
                obs_str = ";".join(str(round(float(o), 4)) for o in obs)
                with open(path+'/logSteps.csv', 'a', encoding="utf-8") as file:
                    sys.stdout = file
                    print(str(n_steps) + ";" + str(time_step.reward.numpy()[0])
                          + ";" + obs_str + ";"
                          + str(action_step.action.numpy()[0]))
                    sys.stdout = original_stdout

            total_return += episode_return*max_rate/n_steps

def init(config_list):
    logging.info("Initializing Agent...")
    tf.compat.v1.enable_v2_behavior()
    tf.compat.v1.logging.set_verbosity(tf.compat.v1.logging.ERROR) # Mute the deprecation warnings.

    json_configs=config_list[0]
    args=config_list[1]
    sim_args=config_list[2]
    log_file_path=config_list[3]
    src_dir=config_list[4]

    agent_configs = json_configs['Agent']
    hyperparams = agent_configs['hyperParameters']

    coloredlogs.install(level=json_configs['Agent']['debugLevel'],
                        fmt='%(asctime)s - %(filename)s:'
                        '%(funcName)s:%(lineno)s | '
                        '%(levelname)s | %(message)s')

    sim_args["enableGym"] = True  # assuming that gym will only work together with agent
    
    #Setup ns3-gym environment as TFPyEnvironment
    ns3_gym_env = ns3env.Ns3Env(port=args.port,
                            simSeed=args.simSeed,
                            startSim=True,
                            simArgs=sim_args,
                            debug=True,
                            src_dir=config_list[4],
                            sim_file=json_configs["StartScript"]["simFile"])
    env = tf_py_environment.TFPyEnvironment(suite_gym.wrap_env(ns3_gym_env))

    q_net = q_network.QNetwork(
        env.observation_spec(),
        env.action_spec(),
        fc_layer_params=hyperparams['fullyConnectedLayer'].split(","))

    optimizer = tf.compat.v1.train.AdamOptimizer(
        learning_rate=hyperparams['learningRate'])

    train_step_counter = tf.Variable(0)  # Counter of Steps.
    train_step = train_utils.create_train_step()

    epsilon_config = hyperparams['epsilon']
    if args.simType == "train":
        epsilon = tf.compat.v1.train.polynomial_decay(
            learning_rate=1.0,
            global_step=train_step,
            decay_steps=epsilon_config['decaySteps'],
            end_learning_rate=epsilon_config['finalValue'])
    elif args.simType == "eval":
        epsilon = epsilon_config['evalValue']

    agent = dqn_agent.DqnAgent(
        env.time_step_spec(),
        env.action_spec(),
        q_network=q_net,
        optimizer=optimizer,
        td_errors_loss_fn=common.element_wise_squared_loss,
        gamma=hyperparams['discount'],
        epsilon_greedy=epsilon,
        train_step_counter=train_step_counter)

    agent.initialize()

    replay_buffer = tf_uniform_replay_buffer.TFUniformReplayBuffer(
        data_spec=agent.collect_data_spec,
        batch_size=env.batch_size,
        max_length=hyperparams['replayBufferMaxLength'])

    dataset = replay_buffer.as_dataset(
        num_parallel_calls=3,
        sample_batch_size=hyperparams['batchSize'],
        num_steps=2).prefetch(3)

    ckpt_dir = os.path.join(src_dir, 'checkpoint')
    if (agent_configs['newPolicy'] and args.simType == "train"):
        subprocess.run(["rm", "-rf", ckpt_dir], check=True)
        logging.info("Deleted existing policy and starting a new train.")

    train_checkpointer = common.Checkpointer(
        ckpt_dir=ckpt_dir,
        max_to_keep=1,
        agent=agent,
        policy=agent.policy,
        replay_buffer=replay_buffer,
        global_step=train_step_counter
    )
    logging.info("Initializing Agent ... Ok!")
    if args.simType == "eval":
        eval_policy(agent_configs, env, agent.policy, log_file_path, args.raAlg)
        if args.raAlg == "drl":
            subprocess.run(["cp", "-r", ckpt_dir, log_file_path], check=True)

    elif args.simType == "train":
        ckpt_step = train_policy(agent_configs, env, ns3_gym_env, agent.collect_policy, replay_buffer,
                                 dataset, agent)
        train_checkpointer.save(global_step=ckpt_step)
        subprocess.run(["cp", "-r", ckpt_dir, log_file_path], check=True)
        print("Saved Checkpoint!")

    logging.info("Finished Agent.")
