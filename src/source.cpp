#include <bits/stdc++.h>
#include "calculation.hpp"
#include "globals.hpp"
#include "profiling.hpp"

using namespace std;

// プロファイリング版のmain関数
int main() {
    cout << "=== GA infection simulation (NSGA-II) - PROFILING VERSION ===" << endl;
    cout << "NSGA-II multi-objective optimization with detailed profiling" << endl;
    cout << "Objectives: Peak, FES, Burden (all minimization)" << endl;
    cout << "=============================================================" << endl;

    cout << "Configuration:" << endl;
    cout << "  Result directory: " << resultDir << endl;
    cout << "  Max generations: " << maxGeneration << endl;
    cout << "  Population size: " << populationSize << endl;
    cout << "  Optimization method: NSGA-II" << endl;
    cout << "  Objectives: 3 (Peak, FES, Burden)" << endl;
    cout << "  Profiling: ENABLED" << endl;
    cout << "=============================================================" << endl;

    // ディレクトリ作成
    string mkdir_cmd = "mkdir -p " + resultDir;
    system(mkdir_cmd.c_str());

    // 実験設定を保存
    string config_file = resultDir + "/config.txt";
    ofstream config_ofs(config_file);
    if (config_ofs.is_open()) {
        config_ofs << "GA Infection Simulation - Pareto Optimization (PROFILING VERSION)\n";
        config_ofs << "Max Generations: " << maxGeneration << "\n";
        config_ofs << "Population Size: " << populationSize << "\n";
        config_ofs << "Max Ith_in: " << max_Ith_in << "\n";
        config_ofs << "Max Lockdown: " << max_lockdown_percentage << "\n";
        config_ofs << "Profiling: ENABLED\n";
        config_ofs << "Start: " << __DATE__ << " " << __TIME__ << "\n";
        config_ofs.close();
    }

    auto start_time = chrono::high_resolution_clock::now();

    cout << "Starting GA optimization with profiling..." << endl;

    // パレート最適化実行（プロファイリング付き）
    Calculation calculation;
    // calculation.GA();
    calculation.GA_optimized();

    auto end_time = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::minutes>(end_time - start_time);

    // 完了時刻を記録
    string finish_file = resultDir + "/finish_time.txt";
    ofstream finish_ofs(finish_file);
    if (finish_ofs.is_open()) {
        finish_ofs << "Completion Time: " << __DATE__ << " " << __TIME__ << "\n";
        finish_ofs << "Duration: " << duration.count() << " minutes\n";
        finish_ofs.close();
    }

    // プロファイリング結果のサマリー表示
    cout << "=============================================================" << endl;
    cout << "GA Optimization Completed!" << endl;
    cout << "Total time: " << duration.count() << " minutes" << endl;
    cout << "Results saved in: " << resultDir << endl;
    cout << endl;

    // 簡単な統計情報を表示
    if (!allGenerationsProfiling.empty()) {
        double total_infection = 0, total_sort = 0, total_selection = 0;
        for (const auto& prof : allGenerationsProfiling) {
            total_infection += prof.infection_simulation_time;
            total_sort += prof.non_dominated_sort_time;
            total_selection += prof.tournament_selection_time;
        }

        cout << "Performance Summary:" << endl;
        cout << "  Total infection simulation time: " << total_infection << " seconds" << endl;
        cout << "  Total non-dominated sort time: " << total_sort << " seconds" << endl;
        cout << "  Total tournament selection time: " << total_selection << " seconds" << endl;
        cout << "  Average infection time per generation: " << total_infection / allGenerationsProfiling.size() << " seconds" << endl;
    }

    cout << "=============================================================" << endl;
    cout << "Detailed profiling results saved to CSV files." << endl;
    cout << "=============================================================" << endl;

    return 0;
}

// 自動再開機能付きmain関数（コメントアウト版）
// int main() {
//     cout << "=== GA infection simulation (NSGA-II) - AUTO RESUME + PROFILING ===" << endl;
//     cout << "NSGA-II multi-objective optimization with auto-resume and profiling" << endl;
//     cout << "Objectives: Peak, FES, Burden (all minimization)" << endl;
//     cout << "===================================================================" << endl;

//     cout << "Configuration:" << endl;
//     cout << "  Result directory: " << resultDir << endl;
//     cout << "  Max generations: " << maxGeneration << endl;
//     cout << "  Population size: " << populationSize << endl;
//     cout << "  Optimization method: NSGA-II" << endl;
//     cout << "  Objectives: 3 (Peak, FES, Burden)" << endl;
//     cout << "  Auto-resume: ENABLED" << endl;
//     cout << "  Profiling: ENABLED" << endl;
//     cout << "===================================================================" << endl;

//     // ディレクトリ作成
//     string mkdir_cmd = "mkdir -p " + resultDir;
//     system(mkdir_cmd.c_str());

//     // 実験設定を保存
//     string config_file = resultDir + "/config.txt";
//     ofstream config_ofs(config_file);
//     if (config_ofs.is_open()) {
//         config_ofs << "GA Infection Simulation - Pareto Optimization (AUTO RESUME + PROFILING)\n";
//         config_ofs << "Max Generations: " << maxGeneration << "\n";
//         config_ofs << "Population Size: " << populationSize << "\n";
//         config_ofs << "Max Ith_in: " << max_Ith_in << "\n";
//         config_ofs << "Max Lockdown: " << max_lockdown_percentage << "\n";
//         config_ofs << "Auto-resume: ENABLED\n";
//         config_ofs << "Profiling: ENABLED\n";
//         config_ofs << "Start: " << __DATE__ << " " << __TIME__ << "\n";
//         config_ofs.close();
//     }

//     auto start_time = chrono::high_resolution_clock::now();

//     cout << "Starting GA optimization (with auto-resume and profiling)..." << endl;

//     // 自動再開機能付きパレート最適化実行
//     Calculation calculation;
//     calculation.autoResumeGA();

//     auto end_time = chrono::high_resolution_clock::now();
//     auto duration = chrono::duration_cast<chrono::minutes>(end_time - start_time);

//     // 完了時刻を記録
//     string finish_file = resultDir + "/finish_time.txt";
//     ofstream finish_ofs(finish_file);
//     if (finish_ofs.is_open()) {
//         finish_ofs << "Completion Time: " << __DATE__ << " " << __TIME__ << "\n";
//         finish_ofs << "Duration: " << duration.count() << " minutes\n";
//         finish_ofs.close();
//     }

//     cout << "===================================================================" << endl;
//     cout << "GA Optimization Completed!" << endl;
//     cout << "Time: " << duration.count() << " minutes" << endl;
//     cout << "Results saved in: " << resultDir << endl;
//     cout << "===================================================================" << endl;

//     return 0;
// }

// テスト用の小規模実行（コメントアウト版）
// int main() {
//     cout << "=== Small-scale test for profiling ===" << endl;

//     // テスト用にパラメータを一時的に変更
//     // const int original_maxGen = maxGeneration;
//     // const int original_popSize = populationSize;
//     // maxGeneration = 5;  // 5世代のみ
//     // populationSize = 50;  // 50個体のみ

//     // ディレクトリ作成
//     system(("mkdir -p " + resultDir).c_str());

//     auto start_time = chrono::high_resolution_clock::now();

//     // パレート最適化実行
//     Calculation calculation;
//     calculation.GA();

//     auto end_time = chrono::high_resolution_clock::now();
//     auto duration = chrono::duration_cast<chrono::seconds>(end_time - start_time);

//     cout << "============================================" << endl;
//     cout << "Small-scale test completed!" << endl;
//     cout << "Execution time: " << duration.count() << " seconds" << endl;
//     cout << "============================================" << endl;

//     return 0;
// }

// 特定のパラメータでの感染シミュレーションテスト（プロファイリング付き）
// int main() {
//     cout << "=== Single Infection Simulation Test with Profiling ===" << endl;

//     // テストパラメータ
//     double test_Ith_in = 0.017;
//     double test_Ith_out = 0.0000;
//     double test_lockdown = 0.634;

//     cout << "Test parameters:" << endl;
//     cout << "  Ith_in: " << test_Ith_in << endl;
//     cout << "  Ith_out: " << test_Ith_out << endl;
//     cout << "  Lockdown: " << test_lockdown << endl;
//     cout << "=======================================================" << endl;

//     auto start_time = chrono::high_resolution_clock::now();

//     Infection infection;
//     infection.infection_part(test_Ith_in, test_Ith_out, test_lockdown);

//     auto end_time = chrono::high_resolution_clock::now();
//     auto duration = chrono::duration_cast<chrono::milliseconds>(end_time - start_time);

//     cout << "Simulation results:" << endl;
//     cout << "  Peak Infected: " << infection.Peak_Infected << endl;
//     cout << "  FES: " << infection.FES << endl;
//     cout << "  Control Day: " << infection.control_day << endl;
//     cout << "  Total Day: " << infection.day << endl;
//     cout << "  Burden: " << infection.control_day * test_lockdown << endl;
//     cout << "  Execution time: " << duration.count() << " milliseconds" << endl;
//     cout << "=======================================================" << endl;

//     return 0;
// }
