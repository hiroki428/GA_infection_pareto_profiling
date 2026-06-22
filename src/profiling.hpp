#pragma once
#include <vector>

// プロファイリング用の構造体
struct ProfilingData {
    double initialization_time;
    double infection_simulation_time;
    double evaluation_time;
    double non_dominated_sort_time;
    double crowding_distance_time;
    double tournament_selection_time;
    double crossover_time;
    double mutation_time;
    double total_generation_time;

    // より詳細な測定項目
    double individual_infection_avg_time;  // 1個体あたりの感染シミュレーション平均時間
    double individual_infection_max_time;  // 1個体の感染シミュレーション最大時間
    double individual_infection_min_time;  // 1個体の感染シミュレーション最小時間
    double dominance_check_time;           // 支配関係チェック時間
    double front_construction_time;        // フロント構築時間
    double distance_calculation_time;      // 距離計算の詳細時間
    double selection_comparison_time;      // 選択時の比較処理時間
    double file_io_time;                   // ファイル入出力時間

    // 感染シミュレーション内の詳細測定
    double infection_network_setup_time;   // ネットワーク構築時間
    double infection_probability_calc_time; // 確率計算時間
    double infection_state_change_time;    // 状態変化処理時間
    double lockdown_unlock_time;           // ロックダウン/解除処理時間

    // カウンタ情報
    int dominance_comparisons_count;         // 支配関係比較回数
    int selection_operations_count;          // 選択操作回数
    int crossover_operations_count;          // 交叉操作回数
    int mutation_operations_count;           // 突然変異操作回数

    // 処理回数のカウント
    int dominance_comparisons;               // 支配関係比較回数
    int distance_calculations;               // 距離計算回数
    int selection_comparisons;               // 選択比較回数

    // デフォルトコンストラクタ
    ProfilingData() :
        initialization_time(0.0),
        infection_simulation_time(0.0),
        evaluation_time(0.0),
        non_dominated_sort_time(0.0),
        crowding_distance_time(0.0),
        tournament_selection_time(0.0),
        crossover_time(0.0),
        mutation_time(0.0),
        total_generation_time(0.0),
        individual_infection_avg_time(0.0),
        individual_infection_max_time(0.0),
        individual_infection_min_time(0.0),
        dominance_check_time(0.0),
        front_construction_time(0.0),
        distance_calculation_time(0.0),
        selection_comparison_time(0.0),
        file_io_time(0.0),
        infection_network_setup_time(0.0),
        infection_probability_calc_time(0.0),
        infection_state_change_time(0.0),
        lockdown_unlock_time(0.0),
        dominance_comparisons_count(0),
        selection_operations_count(0),
        crossover_operations_count(0),
        mutation_operations_count(0),
        dominance_comparisons(0),
        distance_calculations(0),
        selection_comparisons(0) {}
};

// プロファイリング用のグローバル変数
extern ProfilingData currentGenProf;
extern std::vector<ProfilingData> allGenerationsProfiling;
