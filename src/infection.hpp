#pragma once
#include "agent.hpp"
#include <bits/stdc++.h>
#include <vector>

using namespace std;

class Infection{
private:
    double S_to_I_probability, I_to_R_probability;
    Agent agent;

    void cal_probability();
    void time_change(double& local_time);
    void state_change(int& numberS, int& numberI, int& numberR);
    void S_to_I_change(double prime_x, int& numberS, int& numberI);
    void I_to_R_change(double prime_x, int& numberI, int& numberR);
    void lockdown(double lockdown_percentage);
    void unlock(double delta_percentage);

    // 最適化用のエピソード初期化関数
    void initialize_state_for_episode(int& numberS, int& numberI, int& numberR);
    void reset_state_for_episode(int& numberS, int& numberI, int& numberR);

public:
    Infection();
    ~Infection();

    // === 静的メンバー（グローバルlattice管理） ===
    static bool global_lattice_initialized;
    static vector<vector<int>> global_reference_lattice;
    static createSW global_sw;

    // === 公開メンバー関数 ===
    // グローバルlatticeの初期化（GA開始前に1回だけ実行）
    static void initialize_global_lattice(int N, int k, bool isLoop);

    // 従来版（互換性のため残す）
    void infection_part(double Ith_in, double Ith_out, double lockdown_percentage);

    // 最適化版（rewiringのみ実行）
    void infection_part_optimized(double Ith_in, double Ith_out, double lockdown_percentage);

    // エッジ管理
    vector<pair<int, int>> removedEdges;

    // 結果格納用
    double Peak_Infected;
    double FES;
    double day;
    double control_day;

    // === デバッグ・プロファイリング用 ===
    // ネットワーク統計情報の取得
    int getNetworkEdgeCount() const;
    double getAverageDegree() const;
    void printNetworkStats() const;
};