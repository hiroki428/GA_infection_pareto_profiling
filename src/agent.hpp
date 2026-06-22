#pragma once
#include "random.hpp"
#include "smallworld.hpp"
#include <bits/stdc++.h>
#include <unordered_set>

using namespace std;

enum State {
    S,I,R //S:感染0, I:感染1, R:回復2
};

struct pair_hash {//Edgeを管理する為のハッシュ関数
    template <class T1, class T2>
    size_t operator()(const pair<T1, T2>& pair) const {
        return hash<T1>()(pair.first) ^ hash<T2>()(pair.second);
    }
};

class Agent {
public:
    vector<int> state;
    vector< vector<int> > neighbors;
    vector<int> NI;
    vector<int> S_list;
    vector<int> I_list;
    unordered_set<pair<int, int>, pair_hash> originalEdges;

    // 最適化：latticeを事前生成して保持
    vector< vector<int> > reference_lattice;
    bool lattice_initialized;  // latticeが初期化済みかのフラグ

    Random* random;
    createSW sw;

    // コンストラクタでフラグを初期化
    Agent() : lattice_initialized(false) {}

    void initialize_lattice(int N, int k, bool isLoop); // latticeのみ生成
    void initialize_state(int N, int k, float p, bool isLoop, int& numberS, int& numberI, int& numberR);
    void initialize_state_only(int N, int& numberS, int& numberI, int& numberR); // 状態のみ初期化

    // 新規追加：高速な感染シミュレーション用初期化
    void initialize_state_fast(int N, int k, float p, bool isLoop, int& numberS, int& numberI, int& numberR);

    ~Agent() {}
};