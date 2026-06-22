#include "agent.hpp"
#include <chrono>

void Agent::initialize_lattice(int N, int k, bool isLoop) {
    auto t1 = std::chrono::high_resolution_clock::now();
    this->reference_lattice = this->sw.creatingLattice(N, k, isLoop);
    this->lattice_initialized = true;  // フラグを設定
    auto t2 = std::chrono::high_resolution_clock::now();
    double lattice_sec = std::chrono::duration<double>(t2 - t1).count();
    std::cout << "[Lattice INITIAL] : " << lattice_sec << " s\n";
}

void Agent::initialize_state(int N, int k, float p, bool isLoop, int& numberS, int& numberI, int& numberR) {
    using namespace std::chrono;

    // latticeが未初期化の場合のみ生成
    if (!this->lattice_initialized || this->reference_lattice.empty()) {
        auto t1 = high_resolution_clock::now();
        this->reference_lattice = this->sw.creatingLattice(N, k, isLoop);
        this->lattice_initialized = true;
        auto t2 = high_resolution_clock::now();
        double lattice_sec = duration<double>(t2 - t1).count();
        std::cout << "[Lattice INITIAL] : " << lattice_sec << " s\n";
    }

    // smallworldの生成（毎回実行）
    auto t3 = high_resolution_clock::now();
    this->neighbors = this->sw.creatingSW(k, p, isLoop, this->reference_lattice);
    auto t4 = high_resolution_clock::now();
    double rewiring_sec = duration<double>(t4 - t3).count();
    std::cout << "[Rewiring] : " << rewiring_sec << " s\n";

    // 属性の初期化
    auto t5 = high_resolution_clock::now();
    this->state.assign(N, State::S);
    this->NI.assign(N, 0);
    this->S_list.resize(numberS);
    this->I_list.clear();
    this->I_list.reserve(5);
    auto t6 = high_resolution_clock::now();
    double init_sec = duration<double>(t6 - t5).count();
    std::cout << "[Init Attributes] : " << init_sec << " s\n";

    for (int i = 0; i < numberS; ++i) this->S_list[i] = i;

    auto t7 = high_resolution_clock::now();
    while (numberI < 5) {
        int xS = this->random->random((int)this->S_list.size() - 1);
        int num = this->S_list[xS];
        this->state[num] = State::I;
        this->I_list.emplace_back(num);
        iter_swap(this->S_list.begin() + xS, this->S_list.end() - 1);
        this->S_list.pop_back();
        for (int neighbor : this->neighbors[num]) {
            this->NI[neighbor] += 1;
        }
        ++numberI;
        --numberS;
    }
    auto t8 = high_resolution_clock::now();
    double infect_init_sec = duration<double>(t8 - t7).count();
    std::cout << "[Infect Init] : " << infect_init_sec << " s\n";

    auto t9 = high_resolution_clock::now();
    this->originalEdges.clear();
    for (int i = 0; i < N; ++i) {
        for (int neighbor : neighbors[i]) {
            if (i < neighbor) {
                this->originalEdges.insert(make_pair(i, neighbor));
            }
        }
    }
    auto t10 = high_resolution_clock::now();
    double edge_init_sec = duration<double>(t10 - t9).count();
    std::cout << "[Edge Init] : " << edge_init_sec << " s\n";
}

// 新規追加：高速版の初期化関数
void Agent::initialize_state_fast(int N, int k, float p, bool isLoop, int& numberS, int& numberI, int& numberR) {
    using namespace std::chrono;

    // latticeが未初期化の場合はエラー
    if (!this->lattice_initialized || this->reference_lattice.empty()) {
        std::cerr << "ERROR: Lattice not initialized! Call initialize_lattice() first." << std::endl;
        exit(EXIT_FAILURE);
    }

    // smallworldの生成（rewiringのみ、latticeは再利用）
    auto t3 = high_resolution_clock::now();
    this->neighbors = this->sw.creatingSW(k, p, isLoop, this->reference_lattice);
    auto t4 = high_resolution_clock::now();
    double rewiring_sec = duration<double>(t4 - t3).count();
    std::cout << "[Rewiring ONLY] : " << rewiring_sec << " s\n";

    // 属性の初期化
    auto t5 = high_resolution_clock::now();
    this->state.assign(N, State::S);
    this->NI.assign(N, 0);
    numberS = N;
    numberI = 0;
    numberR = 0;
    this->S_list.resize(numberS);
    this->I_list.clear();
    this->I_list.reserve(5);
    auto t6 = high_resolution_clock::now();
    double init_sec = duration<double>(t6 - t5).count();
    std::cout << "[Init Attributes FAST] : " << init_sec << " s\n";

    for (int i = 0; i < numberS; ++i) this->S_list[i] = i;

    auto t7 = high_resolution_clock::now();
    while (numberI < 5) {
        int xS = this->random->random((int)this->S_list.size() - 1);
        int num = this->S_list[xS];
        this->state[num] = State::I;
        this->I_list.emplace_back(num);
        iter_swap(this->S_list.begin() + xS, this->S_list.end() - 1);
        this->S_list.pop_back();
        for (int neighbor : this->neighbors[num]) {
            this->NI[neighbor] += 1;
        }
        ++numberI;
        --numberS;
    }
    auto t8 = high_resolution_clock::now();
    double infect_init_sec = duration<double>(t8 - t7).count();
    std::cout << "[Infect Init FAST] : " << infect_init_sec << " s\n";

    auto t9 = high_resolution_clock::now();
    this->originalEdges.clear();
    for (int i = 0; i < N; ++i) {
        for (int neighbor : neighbors[i]) {
            if (i < neighbor) {
                this->originalEdges.insert(make_pair(i, neighbor));
            }
        }
    }
    auto t10 = high_resolution_clock::now();
    double edge_init_sec = duration<double>(t10 - t9).count();
    std::cout << "[Edge Init FAST] : " << edge_init_sec << " s\n";
}

// 状態のみ初期化（ネットワークは再生成しない）
void Agent::initialize_state_only(int N, int& numberS, int& numberI, int& numberR) {
    using namespace std::chrono;
    auto t5 = high_resolution_clock::now();
    this->state.assign(N, State::S);
    this->NI.assign(N, 0);
    numberS = N;
    numberI = 0;
    numberR = 0;
    this->S_list.resize(numberS);
    this->I_list.clear();
    this->I_list.reserve(5);
    auto t6 = high_resolution_clock::now();
    double init_sec = duration<double>(t6 - t5).count();
    std::cout << "[Init Attributes Only] : " << init_sec << " s\n";

    for (int i = 0; i < numberS; ++i) this->S_list[i] = i;

    auto t7 = high_resolution_clock::now();
    while (numberI < 5) {
        int xS = this->random->random((int)this->S_list.size() - 1);
        int num = this->S_list[xS];
        this->state[num] = State::I;
        this->I_list.emplace_back(num);
        iter_swap(this->S_list.begin() + xS, this->S_list.end() - 1);
        this->S_list.pop_back();
        for (int neighbor : this->neighbors[num]) {
            this->NI[neighbor] += 1;
        }
        ++numberI;
        --numberS;
    }
    auto t8 = high_resolution_clock::now();
    double infect_init_sec = duration<double>(t8 - t7).count();
    std::cout << "[Infect Init Only] : " << infect_init_sec << " s\n";
}