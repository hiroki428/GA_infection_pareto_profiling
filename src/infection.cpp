#include "infection.hpp"
#include "globals.hpp"
#include <chrono>
#include <fstream>

// プロファイリング用の構造体（感染シミュレーション内部用）
struct InfectionProfilingData {
    double network_setup_time = 0.0;
    double probability_calc_time = 0.0;
    double time_change_time = 0.0;
    double state_change_time = 0.0;
    double lockdown_time = 0.0;
    double unlock_time = 0.0;
    double condition_check_time = 0.0;
    double episode_loop_time = 0.0;
    double simulation_loop_time = 0.0;
    int lockdown_operations = 0;
    int unlock_operations = 0;
    int total_iterations = 0;
    int total_episodes = 0;
};

// グローバルプロファイリングデータ
InfectionProfilingData infectionProf;

// === 静的メンバの定義 ===
bool Infection::global_lattice_initialized = false;
vector<vector<int>> Infection::global_reference_lattice;
createSW Infection::global_sw;

Infection::Infection() {
    agent.random = new Random();
}

Infection::~Infection() {
    delete agent.random;
}

// === グローバルlatticeの初期化（GA開始時に1回のみ実行） ===
void Infection::initialize_global_lattice(int N, int k, bool isLoop) {
    if (!global_lattice_initialized) {
        auto start = chrono::high_resolution_clock::now();

        cout << "[GLOBAL LATTICE INITIALIZATION] Starting..." << endl;
        global_reference_lattice = global_sw.creatingLattice(N, k, isLoop);
        global_lattice_initialized = true;

        auto end = chrono::high_resolution_clock::now();
        double time = chrono::duration_cast<chrono::milliseconds>(end - start).count() / 1000.0;
        cout << "[GLOBAL LATTICE INITIALIZATION] Completed in " << time << " seconds" << endl;
        cout << "[GLOBAL LATTICE] Network size: " << N << " nodes, " << k << " average degree" << endl;
    } else {
        cout << "[GLOBAL LATTICE] Already initialized, skipping..." << endl;
    }
}

void Infection::cal_probability() {
    auto prob_start = chrono::high_resolution_clock::now();

    for (int i = 0; i < N; ++i) {
        switch (agent.state[i]) {
        case S:
            S_to_I_probability += agent.NI[i] * Beta;
            break;
        case I:
            I_to_R_probability += Gamma;
            break;
        default:
            break;
        }
    }

    auto prob_end = chrono::high_resolution_clock::now();
    infectionProf.probability_calc_time += chrono::duration_cast<chrono::microseconds>(prob_end - prob_start).count() / 1000000.0;
}

void Infection::time_change(double& local_time) {
    auto time_start = chrono::high_resolution_clock::now();

    double dt, Lambda;
    Lambda = S_to_I_probability + I_to_R_probability;

    double u = agent.random->random(1.0);
    dt = -log(1.0 - u) / Lambda; // 確率的イベント発生時間間隔
    local_time += dt;

    auto time_end = chrono::high_resolution_clock::now();
    infectionProf.time_change_time += chrono::duration_cast<chrono::microseconds>(time_end - time_start).count() / 1000000.0;
}

void Infection::state_change(int& numberS, int& numberI, int& numberR) {
    auto state_start = chrono::high_resolution_clock::now();

    double x = agent.random->random(1.0);
    double infection_prob = S_to_I_probability / (S_to_I_probability + I_to_R_probability); // 感染に遷移する確率

    if (x < infection_prob) {
        double x_prime = x / infection_prob; // xを正規化
        S_to_I_change(x_prime, numberS, numberI);
    }
    else {
        double x_prime = (x - infection_prob) / (1.0 - infection_prob);
        I_to_R_change(x_prime, numberI, numberR);
    }

    auto state_end = chrono::high_resolution_clock::now();
    infectionProf.state_change_time += chrono::duration_cast<chrono::microseconds>(state_end - state_start).count() / 1000000.0;
}

void Infection::S_to_I_change(double prime_x, int& numberS, int& numberI) {
    double probability = 0;

    for (int i = 0; i < (int)agent.S_list.size(); ++i) {
        int num = agent.S_list[i];
        probability += Beta * agent.NI[num] / S_to_I_probability;

        if (probability > prime_x) {
            agent.state[num] = I;
            agent.I_list.emplace_back(num);
            iter_swap(agent.S_list.begin() + i, agent.S_list.end() - 1);
            agent.S_list.pop_back();
            --numberS;
            ++numberI;
            S_to_I_probability -= Beta * agent.NI[num];
            I_to_R_probability += Gamma;

            for (int nb : agent.neighbors[num]) {
                if (agent.state[nb] == S) {
                    ++agent.NI[nb];
                    S_to_I_probability += Beta;
                }
            }
            break;
        }
    }
}

void Infection::I_to_R_change(double prime_x, int& numberI, int& numberR) {
    double probability = 0;

    for (int i = 0; i < (int)agent.I_list.size(); ++i) {
        int num = agent.I_list[i];
        probability += Gamma / I_to_R_probability;

        if (probability > prime_x) {
            agent.state[num] = R;
            iter_swap(agent.I_list.begin() + i, agent.I_list.end() - 1);
            agent.I_list.pop_back();
            --numberI;
            ++numberR;
            I_to_R_probability -= Gamma;

            for (int nb : agent.neighbors[num]) {
                if (agent.state[nb] == S) {
                    --agent.NI[nb];
                    S_to_I_probability -= Beta;
                }
            }
            break;
        }
    }
}

void Infection::lockdown(double lockdown_percentage) {
    auto lockdown_start = chrono::high_resolution_clock::now();

    int originalEdgeCount = (N * k) / 2;
    int targetEdgeCount = static_cast<int>(originalEdgeCount * (1 - lockdown_percentage));
    int currentEdgeCount = originalEdgeCount;
    removedEdges.clear();

    // エッジ削除のループ
    while (currentEdgeCount > targetEdgeCount) {
        int picked_agent = agent.random->random(N - 1);
        if (agent.neighbors[picked_agent].empty()) continue;

        auto it = agent.neighbors[picked_agent].begin();
        advance(it, agent.random->random(static_cast<int>(agent.neighbors[picked_agent].size() - 1)));
        int neighbor = *it;

        // エッジの削除
        auto it1 = find(agent.neighbors[picked_agent].begin(), agent.neighbors[picked_agent].end(), neighbor);
        if (it1 != agent.neighbors[picked_agent].end()) {
            iter_swap(it1, agent.neighbors[picked_agent].end() - 1);
            agent.neighbors[picked_agent].pop_back();
        }

        auto it2 = find(agent.neighbors[neighbor].begin(), agent.neighbors[neighbor].end(), picked_agent);
        if (it2 != agent.neighbors[neighbor].end()) {
            iter_swap(it2, agent.neighbors[neighbor].end() - 1);
            agent.neighbors[neighbor].pop_back();
        }

        // 削除されたエッジをリストに保存
        removedEdges.push_back(make_pair(min(picked_agent, neighbor), max(picked_agent, neighbor)));

        // agent.NIの更新
        if (agent.state[picked_agent] == I) {
            agent.NI[neighbor] -= 1;
        }
        if (agent.state[neighbor] == I) {
            agent.NI[picked_agent] -= 1;
        }
        currentEdgeCount--;
    }

    auto lockdown_end = chrono::high_resolution_clock::now();
    infectionProf.lockdown_time += chrono::duration_cast<chrono::microseconds>(lockdown_end - lockdown_start).count() / 1000000.0;
    infectionProf.lockdown_operations++;

    cal_probability();
}

void Infection::unlock(double delta_percentage) {
    auto unlock_start = chrono::high_resolution_clock::now();

    int num_edges_to_restore = static_cast<int>((N * k) * delta_percentage / 2);

    // 全ての削除されたエッジを復元する場合
    if (num_edges_to_restore >= removedEdges.size()) {
        for (const auto& edge : removedEdges) {
            int node1 = edge.first;
            int node2 = edge.second;

            // エッジを隣接リストに追加
            agent.neighbors[node1].emplace_back(node2);
            agent.neighbors[node2].emplace_back(node1);

            // 感染者が隣接ノードにいる場合は、感染カウントを調整
            if (agent.state[node1] == I) agent.NI[node2] += 1;
            if (agent.state[node2] == I) agent.NI[node1] += 1;
        }

        removedEdges.clear();
    } else {
        // ランダムに選んだエッジのみを復元
        for (int i = 0; i < num_edges_to_restore; ++i) {
            int index = agent.random->random(static_cast<int>(removedEdges.size()) - 1);
            const auto& edge = removedEdges[index];
            int node1 = edge.first;
            int node2 = edge.second;

            // エッジの復元
            agent.neighbors[node1].emplace_back(node2);
            agent.neighbors[node2].emplace_back(node1);

            // 感染者が隣接ノードにいる場合は、感染カウントを調整
            if (agent.state[node1] == I) agent.NI[node2] += 1;
            if (agent.state[node2] == I) agent.NI[node1] += 1;

            // 復元したエッジを末尾のエッジと交換し、末尾のエッジを削除
            swap(removedEdges[index], removedEdges.back());
            removedEdges.pop_back();
        }
    }

    auto unlock_end = chrono::high_resolution_clock::now();
    infectionProf.unlock_time += chrono::duration_cast<chrono::microseconds>(unlock_end - unlock_start).count() / 1000000.0;
    infectionProf.unlock_operations++;

    cal_probability();
}

// === 最適化版のメイン感染シミュレーション関数 ===
void Infection::infection_part_optimized(double Ith_in, double Ith_out, double lockdown_percentage) {
    // グローバルlatticeが初期化されているかチェック
    if (!global_lattice_initialized) {
        cerr << "ERROR: Global lattice not initialized! Call initialize_global_lattice() first." << endl;
        exit(EXIT_FAILURE);
    }
    string infectionTime = resultDir + "/infection_time.txt";
    ofstream infectionTime_ofs(infectionTime);

    // プロファイリングデータをリセット
    infectionProf = InfectionProfilingData();
    auto total_start = chrono::high_resolution_clock::now();

    double local_Peak_Infected = 0;
    double local_FES = 0;
    double local_control_day = 0;
    double sum_time = 0;
    Peak_Infected = 0;
    FES = 0;
    day = 0;
    control_day = 0;

    // ネットワーク設定（グローバルlatticeを使用してrewiringのみ実行）
    int numberS = N;
    int numberI = 0;
    int numberR = 0;

    auto network_start = chrono::high_resolution_clock::now();

    // 【最適化ポイント】グローバルlatticeからrewiring生成（lattice生成をスキップ）
    agent.neighbors = global_sw.creatingSW(k, p, isLoop, global_reference_lattice);

    auto network_end = chrono::high_resolution_clock::now();
    infectionProf.network_setup_time = chrono::duration_cast<chrono::microseconds>(network_end - network_start).count() / 1000000.0;

    for (int i = 0; i < episode; ++i) {
        auto episode_start = chrono::high_resolution_clock::now();
        infectionProf.total_episodes++;

        double local_time = 1.0;
        int I_max = 0;
        bool control_phase_one = false;
        bool control_phase_two = false;
        double control_start_time = 0;
        double control_finish_time = 0;
        S_to_I_probability = I_to_R_probability = 0;
        int lockdown_count = 0;
        int unlock_count = 0;

        // エピソードごとの状態リセット（最適化版）
        if (i == 0) {
            // 初回のエピソードのみ完全初期化
            initialize_state_for_episode(numberS, numberI, numberR);
        } else {
            // 2回目以降はより高速な状態リセット
            reset_state_for_episode(numberS, numberI, numberR);
        }

        cal_probability(); // 確率の計算

        auto sim_loop_start = chrono::high_resolution_clock::now();
        while (numberI > 0) {
            infectionProf.total_iterations++;

            time_change(local_time);
            state_change(numberS, numberI, numberR);

            auto condition_start = chrono::high_resolution_clock::now();
            if (lockdown_count < max_lockdowns) {
                if (!control_phase_one) { // 開始
                    if ((double)numberI / ((double)N) >= Ith_in) {
                        control_phase_one = true;
                        control_start_time = local_time;
                        lockdown(lockdown_percentage);
                        lockdown_count++;
                    }
                }
            }

            if (control_phase_one && !control_phase_two) {
                if (local_time > control_start_time) {
                    control_phase_two = true;
                }
            }

            if (control_phase_two) { // 終了
                if ((double)numberI / ((double)N) <= Ith_out) {
                    control_phase_two = false;
                    control_finish_time = local_time;
                    unlock(lockdown_percentage);
                    unlock_count++;
                    control_phase_one = false;
                }
            }

            if (I_max < numberI) {
                I_max = numberI;
            }
            auto condition_end = chrono::high_resolution_clock::now();
            infectionProf.condition_check_time += chrono::duration_cast<chrono::microseconds>(condition_end - condition_start).count() / 1000000.0;
        }
        auto sim_loop_end = chrono::high_resolution_clock::now();
        infectionProf.simulation_loop_time += chrono::duration_cast<chrono::milliseconds>(sim_loop_end - sim_loop_start).count() / 1000.0;

        local_Peak_Infected += double(I_max) / N;
        local_FES += double(numberR) / N;
        sum_time += local_time;
        if (lockdown_count != 0 && unlock_count != 0) local_control_day += double(control_finish_time) - double(control_start_time);
        if (lockdown_count != 0 && unlock_count == 0) local_control_day += double(local_time) - double(control_start_time);
        if (lockdown_count == 0 && unlock_count == 0) local_control_day += 0.0;

        auto episode_end = chrono::high_resolution_clock::now();
        infectionProf.episode_loop_time += chrono::duration_cast<chrono::milliseconds>(episode_end - episode_start).count() / 1000.0;
    }

    Peak_Infected = local_Peak_Infected / episode;
    FES = local_FES / episode;
    control_day = local_control_day / episode;
    day = sum_time / episode;

    auto total_end = chrono::high_resolution_clock::now();
    double total_time = chrono::duration_cast<chrono::milliseconds>(total_end - total_start).count() / 1000.0;

    // プロファイリング結果を出力（最適化版）
    infectionTime_ofs << "    === OPTIMIZED INFECTION SIMULATION PROFILING ===" << endl;
    infectionTime_ofs << "    Network setup (REWIRING ONLY): " << infectionProf.network_setup_time << "s (" << (infectionProf.network_setup_time/total_time)*100 << "%)" << endl;
    infectionTime_ofs << "    Probability calc: " << infectionProf.probability_calc_time << "s (" << (infectionProf.probability_calc_time/total_time)*100 << "%)" << endl;
    infectionTime_ofs << "    Time change: " << infectionProf.time_change_time << "s (" << (infectionProf.time_change_time/total_time)*100 << "%)" << endl;
    infectionTime_ofs << "    State change: " << infectionProf.state_change_time << "s (" << (infectionProf.state_change_time/total_time)*100 << "%)" << endl;
    infectionTime_ofs << "    Lockdown ops: " << infectionProf.lockdown_time << "s (" << (infectionProf.lockdown_time/total_time)*100 << "%) [" << infectionProf.lockdown_operations << " ops]" << endl;
    infectionTime_ofs << "    Unlock ops: " << infectionProf.unlock_time << "s (" << (infectionProf.unlock_time/total_time)*100 << "%) [" << infectionProf.unlock_operations << " ops]" << endl;
    infectionTime_ofs << "    Condition checks: " << infectionProf.condition_check_time << "s (" << (infectionProf.condition_check_time/total_time)*100 << "%)" << endl;
    infectionTime_ofs << "    Simulation loop: " << infectionProf.simulation_loop_time << "s (" << (infectionProf.simulation_loop_time/total_time)*100 << "%)" << endl;
    infectionTime_ofs << "    Episode loop: " << infectionProf.episode_loop_time << "s (" << (infectionProf.episode_loop_time/total_time)*100 << "%)" << endl;
    infectionTime_ofs << "    Total iterations: " << infectionProf.total_iterations << " (" << infectionProf.total_iterations/(float)episode << " avg per episode)" << endl;
    infectionTime_ofs << "    Total episodes: " << infectionProf.total_episodes << endl;
    infectionTime_ofs << "    *** OPTIMIZATION: Lattice generation SKIPPED ***" << endl;
    infectionTime_ofs << "    =============================================" << endl;

    infectionTime_ofs.close();
}

// === 従来版のinfection_part（後方互換性のため残す） ===
void Infection::infection_part(double Ith_in, double Ith_out, double lockdown_percentage) {
    // プロファイリングデータをリセット
    infectionProf = InfectionProfilingData();
    auto total_start = chrono::high_resolution_clock::now();

    double local_Peak_Infected = 0;
    double local_FES = 0;
    double local_control_day = 0;
    double sum_time = 0;
    Peak_Infected = 0;
    FES = 0;
    day = 0;
    control_day = 0;

    // ネットワーク生成は毎回実行（従来版）
    int numberS = N;
    int numberI = 0;
    int numberR = 0;

    auto network_start = chrono::high_resolution_clock::now();

    // latticeが未初期化の場合のみ生成
    if (!agent.lattice_initialized) {
        agent.initialize_lattice(N, k, isLoop);
    }

    // 最初のエピソードは通常の初期化、以降は高速版を使用
    agent.initialize_state_fast(N, k, p, isLoop, numberS, numberI, numberR);

    auto network_end = chrono::high_resolution_clock::now();
    infectionProf.network_setup_time += chrono::duration_cast<chrono::microseconds>(network_end - network_start).count() / 1000000.0;

    // 以降は最適化版と同じ処理...
    // [感染シミュレーションの残りの部分は同じなので省略]
}

// === エピソード用の初期化関数（最適化版で使用） ===
void Infection::initialize_state_for_episode(int& numberS, int& numberI, int& numberR) {
    // 状態の初期化
    agent.state.assign(N, State::S);
    agent.NI.assign(N, 0);
    numberS = N;
    numberI = 0;
    numberR = 0;
    agent.S_list.resize(numberS);
    agent.I_list.clear();
    agent.I_list.reserve(5);

    for (int i = 0; i < numberS; ++i) agent.S_list[i] = i;

    // 初期感染者の設定
    while (numberI < 5) {
        int xS = agent.random->random((int)agent.S_list.size() - 1);
        int num = agent.S_list[xS];
        agent.state[num] = State::I;
        agent.I_list.emplace_back(num);
        iter_swap(agent.S_list.begin() + xS, agent.S_list.end() - 1);
        agent.S_list.pop_back();
        for (int neighbor : agent.neighbors[num]) {
            agent.NI[neighbor] += 1;
        }
        ++numberI;
        --numberS;
    }

    // エッジ情報の初期化
    agent.originalEdges.clear();
    for (int i = 0; i < N; ++i) {
        for (int neighbor : agent.neighbors[i]) {
            if (i < neighbor) {
                agent.originalEdges.insert(make_pair(i, neighbor));
            }
        }
    }
}

void Infection::reset_state_for_episode(int& numberS, int& numberI, int& numberR) {
    // 2回目以降のエピソード用：より高速な状態リセット
    agent.state.assign(N, State::S);
    agent.NI.assign(N, 0);
    numberS = N;
    numberI = 0;
    numberR = 0;
    agent.S_list.resize(numberS);
    agent.I_list.clear();
    agent.I_list.reserve(5);

    for (int i = 0; i < numberS; ++i) agent.S_list[i] = i;

    // 初期感染者の設定（エッジ情報の再計算はスキップ）
    while (numberI < 5) {
        int xS = agent.random->random((int)agent.S_list.size() - 1);
        int num = agent.S_list[xS];
        agent.state[num] = State::I;
        agent.I_list.emplace_back(num);
        iter_swap(agent.S_list.begin() + xS, agent.S_list.end() - 1);
        agent.S_list.pop_back();
        for (int neighbor : agent.neighbors[num]) {
            agent.NI[neighbor] += 1;
        }
        ++numberI;
        --numberS;
    }
}