#include <bits/stdc++.h>
#include "calculation.hpp"
#include "globals.hpp"
#include "profiling.hpp"

using namespace std;

// 目的関数の評価（3つの目的関数を独立して計算）
void Calculation::evaluateObjectives(ParetoIndividual& individual) {
    individual.objective1 = individual.infection_peak_infected;// 目的関数1: Peak（最小化）- 最大同時感染者数
    individual.objective2 = individual.infection_fes;// 目的関数2: FES（最小化）- 最終感染者数
    individual.objective3 = individual.infection_control_day * individual.lockdown_percentage;// 目的関数3: Burden（最小化）- 制御コスト
}

// 支配関係の判定
bool Calculation::dominates(const ParetoIndividual& a, const ParetoIndividual& b) {
    auto dominance_start = chrono::high_resolution_clock::now();

    // aがbを支配する条件：
    // 1. すべての目的関数でa <= b （最小化問題）
    // 2. 少なくとも1つの目的関数でa < b

    bool atLeastOneBetter = false;

    // Peak（最小化問題なので、小さい方が良い）
    if (a.objective1 > b.objective1) {
        auto dominance_end = chrono::high_resolution_clock::now();
        currentGenProf.dominance_check_time += chrono::duration_cast<chrono::microseconds>(dominance_end - dominance_start).count() / 1000000.0;
        currentGenProf.dominance_comparisons++;
        return false;
    }
    if (a.objective1 < b.objective1) atLeastOneBetter = true;

    // FES（最小化問題）
    if (a.objective2 > b.objective2) {
        auto dominance_end = chrono::high_resolution_clock::now();
        currentGenProf.dominance_check_time += chrono::duration_cast<chrono::microseconds>(dominance_end - dominance_start).count() / 1000000.0;
        currentGenProf.dominance_comparisons++;
        return false;
    }
    if (a.objective2 < b.objective2) atLeastOneBetter = true;

    // Burden（最小化問題）
    if (a.objective3 > b.objective3) {
        auto dominance_end = chrono::high_resolution_clock::now();
        currentGenProf.dominance_check_time += chrono::duration_cast<chrono::microseconds>(dominance_end - dominance_start).count() / 1000000.0;
        currentGenProf.dominance_comparisons++;
        return false;
    }
    if (a.objective3 < b.objective3) atLeastOneBetter = true;

    auto dominance_end = chrono::high_resolution_clock::now();
    currentGenProf.dominance_check_time += chrono::duration_cast<chrono::microseconds>(dominance_end - dominance_start).count() / 1000000.0;
    currentGenProf.dominance_comparisons++;

    return atLeastOneBetter;
}

// 高速非支配ソート（NSGA-II）
void Calculation::fastNonDominatedSort(vector<ParetoIndividual>& population, vector<vector<int>>& fronts) {
    auto sort_detailed_start = chrono::high_resolution_clock::now();

    int n = population.size();
    if (n == 0) {
        fronts.clear();
        return;
    }

    // 初期化
    for (int i = 0; i < n; ++i) {
        population[i].dominationCount = 0;
        population[i].dominatedSolutions.clear();
        population[i].rank = -1;  // 初期値設定
    }

    fronts.clear();
    fronts.push_back(vector<int>());  // 第0フロントを作成

    auto dominance_calc_start = chrono::high_resolution_clock::now();

    // 支配関係の計算
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (i != j) {
                if (dominates(population[i], population[j])) {
                    population[i].dominatedSolutions.push_back(j);
                } else if (dominates(population[j], population[i])) {
                    population[i].dominationCount++;
                }
            }
        }

        // 第1フロントの判定
        if (population[i].dominationCount == 0) {
            population[i].rank = 0;
            fronts[0].push_back(i);
        }
    }

    auto dominance_calc_end = chrono::high_resolution_clock::now();
    double dominance_calc_time = chrono::duration_cast<chrono::milliseconds>(dominance_calc_end - dominance_calc_start).count() / 1000.0;

    auto front_construction_start = chrono::high_resolution_clock::now();

    // 後続フロントの構築
    int currentFront = 0;
    while (currentFront < static_cast<int>(fronts.size()) && !fronts[currentFront].empty()) {
        vector<int> nextFront;

        for (int i : fronts[currentFront]) {
            for (int j : population[i].dominatedSolutions) {
                population[j].dominationCount--;
                if (population[j].dominationCount == 0) {
                    population[j].rank = currentFront + 1;
                    nextFront.push_back(j);
                }
            }
        }

        currentFront++;
        if (!nextFront.empty()) {
            fronts.push_back(nextFront);
        }

        // 安全チェック: 無限ループ防止
        if (currentFront > n) {
            cout << "ERROR: Too many fronts generated!" << endl;
            break;
        }
    }

    auto front_construction_end = chrono::high_resolution_clock::now();
    currentGenProf.front_construction_time = chrono::duration_cast<chrono::milliseconds>(front_construction_end - front_construction_start).count() / 1000.0;

    auto sort_detailed_end = chrono::high_resolution_clock::now();
    cout << "  Detailed sort timing - Dominance calc: " << dominance_calc_time
         << "s, Front construction: " << currentGenProf.front_construction_time << "s" << endl;
}

// 混雑距離の計算
void Calculation::calculateCrowdingDistance(vector<ParetoIndividual>& population, const vector<int>& front) {
    int frontSize = front.size();

    if (frontSize <= 2) {
        // フロントサイズが2以下の場合は全て無限大
        for (int i : front) {
            population[i].crowdingDistance = INFINITY;
        }
        return;
    }

    // 混雑距離を0で初期化
    for (int i : front) {
        population[i].crowdingDistance = 0.0;
    }

    // 各目的関数について計算
    for (int obj = 0; obj < 3; ++obj) {
        // フロント内の個体をソート
        vector<int> sortedIndices = front;
        sort(sortedIndices.begin(), sortedIndices.end(),
             [&](int a, int b) {
                 if (obj == 0) {
                     return population[a].objective1 < population[b].objective1;
                 } else if (obj == 1) {
                     return population[a].objective2 < population[b].objective2;
                 } else {
                     return population[a].objective3 < population[b].objective3;
                 }
             });

        // 境界個体は無限大
        population[sortedIndices[0]].crowdingDistance = INFINITY;
        population[sortedIndices[frontSize-1]].crowdingDistance = INFINITY;

        // 目的関数の範囲を計算
        double objRange;
        if (obj == 0) {
            objRange = population[sortedIndices[frontSize-1]].objective1 - population[sortedIndices[0]].objective1;
        } else if (obj == 1) {
            objRange = population[sortedIndices[frontSize-1]].objective2 - population[sortedIndices[0]].objective2;
        } else {
            objRange = population[sortedIndices[frontSize-1]].objective3 - population[sortedIndices[0]].objective3;
        }

        if (objRange > 0) {  // 0除算防止
            // 中間個体の距離計算
            for (int i = 1; i < frontSize - 1; ++i) {
                double distance = 0.0;
                if (obj == 0) {
                    distance = (population[sortedIndices[i+1]].objective1 - population[sortedIndices[i-1]].objective1) / objRange;
                } else if (obj == 1) {
                    distance = (population[sortedIndices[i+1]].objective2 - population[sortedIndices[i-1]].objective2) / objRange;
                } else {
                    distance = (population[sortedIndices[i+1]].objective3 - population[sortedIndices[i-1]].objective3) / objRange;
                }
                population[sortedIndices[i]].crowdingDistance += distance;
            }
        }
    }
}

// トーナメント選択（ランクと混雑距離に基づく）
void Calculation::tournamentSelection(const vector<ParetoIndividual>& population, vector<ParetoIndividual>& newPopulation) {
    newPopulation.clear();
    newPopulation.reserve(population.size());

    for (int i = 0; i < population.size(); ++i) {
        // 2個体をランダム選択
        int idx1 = random->random(int(population.size() - 1));
        int idx2 = random->random(int(population.size() - 1));
        while (idx2 == idx1) {
            idx2 = random->random(int(population.size() - 1));
        }

        const ParetoIndividual& ind1 = population[idx1];
        const ParetoIndividual& ind2 = population[idx2];

        // 選択基準：ランク -> 混雑距離
        if (ind1.rank < ind2.rank) {
            newPopulation.emplace_back(ind1);
        } else if (ind1.rank > ind2.rank) {
            newPopulation.emplace_back(ind2);
        } else {
            // ランクが同じ場合は混雑距離で判定
            if (ind1.crowdingDistance > ind2.crowdingDistance) {
                newPopulation.emplace_back(ind1);
            } else {
                newPopulation.emplace_back(ind2);
            }
        }
    }
}

// パレート用の交叉（ParetoIndividual版）
void Calculation::crossover(vector<ParetoIndividual>& newPopulation) {
    int popu_cross = 0;
    vector<int> crossIndex(populationSize);
    for (int i = 0; i < populationSize; ++i) crossIndex[i] = i;

    while (popu_cross < crossover_rate * populationSize && crossIndex.size() >= 2) {
        int index1 = random->random(int(crossIndex.size() - 1));
        int selectedIndex1 = crossIndex[index1];

        int index2 = random->random(int(crossIndex.size() - 1));
        while (index2 == index1) {
            index2 = random->random(int(crossIndex.size() - 1));
        }
        int selectedIndex2 = crossIndex[index2];

        ParetoIndividual& pair1 = newPopulation[selectedIndex1];
        ParetoIndividual& pair2 = newPopulation[selectedIndex2];

        if (pair1.Ith_in > pair2.Ith_out && pair2.Ith_in > pair1.Ith_out) {
            int random_cross = random->random(2);

            switch (random_cross) {
                case 0:
                    swap(pair1.Ith_in, pair2.Ith_in);
                    break;
                case 1:
                    swap(pair1.Ith_out, pair2.Ith_out);
                    break;
                case 2:
                    swap(pair1.lockdown_percentage, pair2.lockdown_percentage);
                    break;
            }
        }

        iter_swap(crossIndex.begin() + index1, crossIndex.end() - 1);
        crossIndex.pop_back();
        iter_swap(crossIndex.begin() + index2, crossIndex.end() - 1);
        crossIndex.pop_back();
        popu_cross += 2;
    }
}

// パレート用の突然変異（ParetoIndividual版）
void Calculation::mutate(vector<ParetoIndividual>& newPopulation) {
    int popu_muta = 0;
    vector<int> mutateIndex(populationSize);
    for (int i = 0; i < populationSize; ++i) mutateIndex[i] = i;

    while (popu_muta < mutation_rate * populationSize && !mutateIndex.empty()) {
        int index3 = random->random(int(mutateIndex.size() - 1));
        int mu_index = mutateIndex[index3];
        iter_swap(mutateIndex.begin() + index3, mutateIndex.end() - 1);
        mutateIndex.pop_back();

        int which_gene = random->random(3);
        switch (which_gene) {
            case 0: // Ith_inの変異
                newPopulation[mu_index].Ith_in = random->random(newPopulation[mu_index].Ith_out, max_Ith_in);
                break;
            case 1: // Ith_outの変異
                newPopulation[mu_index].Ith_out = random->random(newPopulation[mu_index].Ith_in);
                break;
            case 2: // lockdown_percentageの変異
                newPopulation[mu_index].lockdown_percentage = random->random(max_lockdown_percentage);
                break;
        }
        ++popu_muta;
    }
}

// プロファイリング結果を出力する関数
void Calculation::outputProfilingResults() {
    string profiling_file = resultDir + "/detailed_profiling_results.csv";
    ofstream ofs(profiling_file);

    if (ofs.is_open()) {
        // ヘッダー行（詳細版）
        ofs << "Generation,Initialization,InfectionSimulation,IndividualInfectionAvg,IndividualInfectionMax,IndividualInfectionMin,"
            << "Evaluation,NonDominatedSort,DominanceCheck,FrontConstruction,CrowdingDistance,"
            << "TournamentSelection,Crossover,Mutation,FileIO,TotalGeneration,"
            << "DominanceComparisons,DistanceCalculations,SelectionComparisons" << endl;

        // 各世代のデータ
        for (int i = 0; i < allGenerationsProfiling.size(); ++i) {
            const ProfilingData& prof = allGenerationsProfiling[i];
            ofs << i << ","
                << prof.initialization_time << ","
                << prof.infection_simulation_time << ","
                << prof.individual_infection_avg_time << ","
                << prof.individual_infection_max_time << ","
                << prof.individual_infection_min_time << ","
                << prof.evaluation_time << ","
                << prof.non_dominated_sort_time << ","
                << prof.dominance_check_time << ","
                << prof.front_construction_time << ","
                << prof.crowding_distance_time << ","
                << prof.tournament_selection_time << ","
                << prof.crossover_time << ","
                << prof.mutation_time << ","
                << prof.file_io_time << ","
                << prof.total_generation_time << ","
                << prof.dominance_comparisons << ","
                << prof.distance_calculations << ","
                << prof.selection_comparisons << endl;
        }
        ofs.close();
        cout << "Detailed profiling results saved to: " << profiling_file << endl;
    }

    // 基本統計情報も出力
    string basic_file = resultDir + "/basic_profiling_results.csv";
    ofstream basic_ofs(basic_file);

    if (basic_ofs.is_open()) {
        // 基本ヘッダー行
        basic_ofs << "Generation,Initialization,InfectionSimulation,Evaluation,NonDominatedSort,CrowdingDistance,TournamentSelection,Crossover,Mutation,TotalGeneration" << endl;

        // 各世代の基本データ
        for (int i = 0; i < allGenerationsProfiling.size(); ++i) {
            const ProfilingData& prof = allGenerationsProfiling[i];
            basic_ofs << i << ","
                      << prof.initialization_time << ","
                      << prof.infection_simulation_time << ","
                      << prof.evaluation_time << ","
                      << prof.non_dominated_sort_time << ","
                      << prof.crowding_distance_time << ","
                      << prof.tournament_selection_time << ","
                      << prof.crossover_time << ","
                      << prof.mutation_time << ","
                      << prof.total_generation_time << endl;
        }
        basic_ofs.close();
        cout << "Basic profiling results saved to: " << basic_file << endl;
    }

    // 詳細統計情報も出力
    string stats_file = resultDir + "/detailed_profiling_statistics.txt";
    ofstream stats_ofs(stats_file);

    if (stats_ofs.is_open()) {
        double total_init = 0, total_infection = 0, total_eval = 0, total_sort = 0,
               total_crowd = 0, total_tournament = 0, total_cross = 0, total_mut = 0,
               total_dominance = 0, total_front = 0, total_fileio = 0;
        double total_ind_avg = 0, total_ind_max = 0, total_ind_min = 0;
        int total_dom_comp = 0, total_dist_calc = 0, total_sel_comp = 0;

        for (const auto& prof : allGenerationsProfiling) {
            total_init += prof.initialization_time;
            total_infection += prof.infection_simulation_time;
            total_eval += prof.evaluation_time;
            total_sort += prof.non_dominated_sort_time;
            total_crowd += prof.crowding_distance_time;
            total_tournament += prof.tournament_selection_time;
            total_cross += prof.crossover_time;
            total_mut += prof.mutation_time;
            total_dominance += prof.dominance_check_time;
            total_front += prof.front_construction_time;
            total_fileio += prof.file_io_time;
            total_ind_avg += prof.individual_infection_avg_time;
            total_ind_max += prof.individual_infection_max_time;
            total_ind_min += prof.individual_infection_min_time;
            total_dom_comp += prof.dominance_comparisons;
            total_dist_calc += prof.distance_calculations;
            total_sel_comp += prof.selection_comparisons;
        }

        int num_gens = allGenerationsProfiling.size();

        stats_ofs << "=== Detailed Profiling Statistics ===" << endl;
        stats_ofs << "Number of generations: " << num_gens << endl << endl;

        stats_ofs << "=== TOTAL TIMES ===" << endl;
        stats_ofs << "Initialization: " << total_init << " seconds" << endl;
        stats_ofs << "Infection Simulation: " << total_infection << " seconds" << endl;
        stats_ofs << "  - Individual avg: " << total_ind_avg / num_gens << " seconds/individual" << endl;
        stats_ofs << "  - Individual max: " << total_ind_max / num_gens << " seconds" << endl;
        stats_ofs << "  - Individual min: " << total_ind_min / num_gens << " seconds" << endl;
        stats_ofs << "Evaluation: " << total_eval << " seconds" << endl;
        stats_ofs << "Non-dominated Sort: " << total_sort << " seconds" << endl;
        stats_ofs << "  - Dominance checks: " << total_dominance << " seconds" << endl;
        stats_ofs << "  - Front construction: " << total_front << " seconds" << endl;
        stats_ofs << "Crowding Distance: " << total_crowd << " seconds" << endl;
        stats_ofs << "Tournament Selection: " << total_tournament << " seconds" << endl;
        stats_ofs << "Crossover: " << total_cross << " seconds" << endl;
        stats_ofs << "Mutation: " << total_mut << " seconds" << endl;
        stats_ofs << "File I/O: " << total_fileio << " seconds" << endl;
        stats_ofs << endl;

        stats_ofs << "=== AVERAGE TIMES PER GENERATION ===" << endl;
        stats_ofs << "Initialization: " << total_init / num_gens << " seconds" << endl;
        stats_ofs << "Infection Simulation: " << total_infection / num_gens << " seconds" << endl;
        stats_ofs << "Evaluation: " << total_eval / num_gens << " seconds" << endl;
        stats_ofs << "Non-dominated Sort: " << total_sort / num_gens << " seconds" << endl;
        stats_ofs << "Crowding Distance: " << total_crowd / num_gens << " seconds" << endl;
        stats_ofs << "Tournament Selection: " << total_tournament / num_gens << " seconds" << endl;
        stats_ofs << "Crossover: " << total_cross / num_gens << " seconds" << endl;
        stats_ofs << "Mutation: " << total_mut / num_gens << " seconds" << endl;
        stats_ofs << "File I/O: " << total_fileio / num_gens << " seconds" << endl;
        stats_ofs << endl;

        stats_ofs << "=== OPERATION COUNTS ===" << endl;
        stats_ofs << "Total dominance comparisons: " << total_dom_comp << endl;
        stats_ofs << "Total distance calculations: " << total_dist_calc << endl;
        stats_ofs << "Total selection comparisons: " << total_sel_comp << endl;
        stats_ofs << "Avg dominance comparisons per generation: " << total_dom_comp / num_gens << endl;
        stats_ofs << "Avg distance calculations per generation: " << total_dist_calc / num_gens << endl;
        stats_ofs << "Avg selection comparisons per generation: " << total_sel_comp / num_gens << endl;
        stats_ofs << endl;

        stats_ofs << "=== BOTTLENECK ANALYSIS ===" << endl;
        double total_time = total_init + total_infection + total_eval + total_sort +
                           total_crowd + total_tournament + total_cross + total_mut + total_fileio;

        stats_ofs << "Infection Simulation: " << (total_infection / total_time) * 100 << "% of total time" << endl;
        stats_ofs << "Non-dominated Sort: " << (total_sort / total_time) * 100 << "% of total time" << endl;
        stats_ofs << "Crowding Distance: " << (total_crowd / total_time) * 100 << "% of total time" << endl;
        stats_ofs << "Tournament Selection: " << (total_tournament / total_time) * 100 << "% of total time" << endl;
        stats_ofs << "File I/O: " << (total_fileio / total_time) * 100 << "% of total time" << endl;
        stats_ofs << "Other operations: " << ((total_eval + total_cross + total_mut + total_init) / total_time) * 100 << "% of total time" << endl;

        stats_ofs.close();
        cout << "Detailed profiling statistics saved to: " << stats_file << endl;
    }
}

void Calculation::GA() {
    random = new Random();
    vector<ParetoIndividual> population;
    population.reserve(populationSize);
    int generation = 0;

    cout << "Initializing population for Pareto optimization..." << endl;

    // 初期化処理の時間測定
    auto init_start = chrono::high_resolution_clock::now();

    // 初期個体群の生成
    for (int i = 0; i < populationSize; ++i) {
        double Ithin = random->random(max_Ith_in);
        double Ithout = random->random(Ithin);
        population.emplace_back(Ithin, Ithout, random->random(max_lockdown_percentage));
    }

    auto init_end = chrono::high_resolution_clock::now();
    currentGenProf.initialization_time = chrono::duration_cast<chrono::milliseconds>(init_end - init_start).count() / 1000.0;

    cout << "Starting Pareto optimization..." << endl;

    // メインループ
    while (generation < maxGeneration) {
        auto gen_start = chrono::high_resolution_clock::now();

        cout << "Generation " << generation << "..." << endl;

        // 感染シミュレーションの時間測定
        auto infection_start = chrono::high_resolution_clock::now();

        vector<double> individual_times;  // 各個体の実行時間を記録

        // 感染シミュレーション（順次実行）
        // #pragma omp parallel for
        for (int i = 0; i < populationSize; ++i) {
            auto individual_start = chrono::high_resolution_clock::now();

            Infection infection;
            infection.infection_part(
                population[i].Ith_in,
                population[i].Ith_out,
                population[i].lockdown_percentage
            );
            population[i].infection_peak_infected = infection.Peak_Infected;
            population[i].infection_fes = infection.FES;
            population[i].infection_control_day = infection.control_day;

            auto individual_end = chrono::high_resolution_clock::now();
            double individual_time = chrono::duration_cast<chrono::milliseconds>(individual_end - individual_start).count() / 1000.0;
            individual_times.push_back(individual_time);
        }

        // 個体別実行時間の統計計算
        if (!individual_times.empty()) {
            currentGenProf.individual_infection_avg_time = accumulate(individual_times.begin(), individual_times.end(), 0.0) / individual_times.size();
            currentGenProf.individual_infection_max_time = *max_element(individual_times.begin(), individual_times.end());
            currentGenProf.individual_infection_min_time = *min_element(individual_times.begin(), individual_times.end());
        }

        auto infection_end = chrono::high_resolution_clock::now();
        currentGenProf.infection_simulation_time = chrono::duration_cast<chrono::milliseconds>(infection_end - infection_start).count() / 1000.0;

        // 目的関数の評価の時間測定
        auto eval_start = chrono::high_resolution_clock::now();

        for (int i = 0; i < populationSize; ++i) {
            evaluateObjectives(population[i]);
        }

        auto eval_end = chrono::high_resolution_clock::now();
        currentGenProf.evaluation_time = chrono::duration_cast<chrono::milliseconds>(eval_end - eval_start).count() / 1000.0;

        // 非支配ソートの時間測定
        auto sort_start = chrono::high_resolution_clock::now();

        vector<vector<int>> fronts;
        fronts.reserve(populationSize);
        fastNonDominatedSort(population, fronts);

        auto sort_end = chrono::high_resolution_clock::now();
        currentGenProf.non_dominated_sort_time = chrono::duration_cast<chrono::milliseconds>(sort_end - sort_start).count() / 1000.0;

        // 混雑距離計算の時間測定
        auto crowd_start = chrono::high_resolution_clock::now();

        for (const auto& front : fronts) {
            calculateCrowdingDistance(population, front);
        }

        auto crowd_end = chrono::high_resolution_clock::now();
        currentGenProf.crowding_distance_time = chrono::duration_cast<chrono::milliseconds>(crowd_end - crowd_start).count() / 1000.0;

        // 進捗表示
        if (!fronts.empty()) {
            cout << "  Front 0 size: " << fronts[0].size() << ", Total fronts: " << fronts.size() << endl;
        }

        // 各世代の詳細データを保存
        auto file_io_start = chrono::high_resolution_clock::now();

        string file2 = resultDir + "/generation=" + to_string(generation) + ".csv";
        ofstream ofs2(file2);
        if (ofs2.is_open()) {
            ofs2 << "Ith_in,Ith_out,lockdown_percentage,Peak,FES,Control_day,Objective1,Objective2,Objective3,Rank,CrowdingDistance" << endl;
            for (int i = 0; i < populationSize; ++i) {
                const auto& ind = population[i];
                ofs2 << ind.Ith_in << "," << ind.Ith_out << "," << ind.lockdown_percentage << ","
                     << ind.infection_peak_infected << "," << ind.infection_fes << "," << ind.infection_control_day << ","
                     << ind.objective1 << "," << ind.objective2 << "," << ind.objective3 << ","
                     << ind.rank << "," << ind.crowdingDistance << endl;
            }
            ofs2.close();
        }

        auto file_io_end = chrono::high_resolution_clock::now();
        currentGenProf.file_io_time = chrono::duration_cast<chrono::milliseconds>(file_io_end - file_io_start).count() / 1000.0;

        // 最大世代数に達したら終了
        if (generation >= maxGeneration - 1) {
            auto gen_end = chrono::high_resolution_clock::now();
            currentGenProf.total_generation_time = chrono::duration_cast<chrono::milliseconds>(gen_end - gen_start).count() / 1000.0;
            allGenerationsProfiling.push_back(currentGenProf);
            break;
        }

        // トーナメント選択の時間測定
        auto tournament_start = chrono::high_resolution_clock::now();

        vector<ParetoIndividual> newPopulation;
        tournamentSelection(population, newPopulation);

        auto tournament_end = chrono::high_resolution_clock::now();
        currentGenProf.tournament_selection_time = chrono::duration_cast<chrono::milliseconds>(tournament_end - tournament_start).count() / 1000.0;

        // 交叉の時間測定
        auto crossover_start = chrono::high_resolution_clock::now();

        crossover(newPopulation);

        auto crossover_end = chrono::high_resolution_clock::now();
        currentGenProf.crossover_time = chrono::duration_cast<chrono::milliseconds>(crossover_end - crossover_start).count() / 1000.0;

        // 突然変異の時間測定
        auto mutation_start = chrono::high_resolution_clock::now();

        mutate(newPopulation);

        auto mutation_end = chrono::high_resolution_clock::now();
        currentGenProf.mutation_time = chrono::duration_cast<chrono::milliseconds>(mutation_end - mutation_start).count() / 1000.0;

        population = std::move(newPopulation);

        auto gen_end = chrono::high_resolution_clock::now();
        currentGenProf.total_generation_time = chrono::duration_cast<chrono::milliseconds>(gen_end - gen_start).count() / 1000.0;

        // 各世代のプロファイリング情報をリアルタイム出力
        cout << "  === Detailed Timing ====" << endl;
        cout << "  Infection (Total): " << currentGenProf.infection_simulation_time << "s" << endl;
        cout << "    - Avg per individual: " << currentGenProf.individual_infection_avg_time << "s" << endl;
        cout << "    - Max individual: " << currentGenProf.individual_infection_max_time << "s" << endl;
        cout << "    - Min individual: " << currentGenProf.individual_infection_min_time << "s" << endl;
        cout << "  Non-dominated Sort: " << currentGenProf.non_dominated_sort_time << "s" << endl;
        cout << "    - Dominance checks: " << currentGenProf.dominance_check_time << "s (" << currentGenProf.dominance_comparisons << " comparisons)" << endl;
        cout << "    - Front construction: " << currentGenProf.front_construction_time << "s" << endl;
        cout << "  Crowding Distance: " << currentGenProf.crowding_distance_time << "s" << endl;
        cout << "  Tournament Selection: " << currentGenProf.tournament_selection_time << "s" << endl;
        cout << "  File I/O: " << currentGenProf.file_io_time << "s" << endl;
        cout << "  Generation Total: " << currentGenProf.total_generation_time << "s" << endl;
        cout << "  ========================" << endl;

        allGenerationsProfiling.push_back(currentGenProf);
        currentGenProf = ProfilingData(); // リセット

        ++generation;
    }

    // 最終結果の保存（パレートフロント）
    string final_file = resultDir + "/final_pareto_front.csv";
    ofstream final_ofs(final_file);
    if (final_ofs.is_open()) {
        final_ofs << "Ith_in,Ith_out,lockdown_percentage,Peak,FES,Control_day,Objective1,Objective2,Objective3" << endl;
        for (int i = 0; i < populationSize; ++i) {
            if (population[i].rank == 0) { // パレートフロントのみ
                const auto& ind = population[i];
                final_ofs << ind.Ith_in << "," << ind.Ith_out << "," << ind.lockdown_percentage << ","
                         << ind.infection_peak_infected << "," << ind.infection_fes << "," << ind.infection_control_day << ","
                         << ind.objective1 << "," << ind.objective2 << "," << ind.objective3 << endl;
            }
        }
        final_ofs.close();
        cout << "Final Pareto front saved to: " << final_file << endl;
    }

    // プロファイリング結果の出力
    outputProfilingResults();

    delete random;
    cout << "Pareto optimization completed!" << endl;
}

void Calculation::GA_optimized() {
    random = new Random();
    vector<ParetoIndividual> population;
    population.reserve(populationSize);
    int generation = 0;

    cout << "=== OPTIMIZED GA WITH PRE-GENERATED LATTICE ===" << endl;
    cout << "Initializing lattice network (one-time setup)..." << endl;

    // 【重要】latticeの事前生成（全GA実行中で1回のみ）
    auto lattice_init_start = chrono::high_resolution_clock::now();

    // グローバルlatticeの初期化
    Infection::initialize_global_lattice(N, k, isLoop);

    auto lattice_init_end = chrono::high_resolution_clock::now();
    double lattice_init_time = chrono::duration_cast<chrono::milliseconds>(lattice_init_end - lattice_init_start).count() / 1000.0;
    cout << "Global lattice initialization completed: " << lattice_init_time << "s" << endl;

    cout << "Initializing population for Pareto optimization..." << endl;

    // 初期化処理の時間測定
    auto init_start = chrono::high_resolution_clock::now();

    // 初期個体群の生成
    for (int i = 0; i < populationSize; ++i) {
        double Ithin = random->random(max_Ith_in);
        double Ithout = random->random(Ithin);
        population.emplace_back(Ithin, Ithout, random->random(max_lockdown_percentage));
    }

    auto init_end = chrono::high_resolution_clock::now();
    currentGenProf.initialization_time = chrono::duration_cast<chrono::milliseconds>(init_end - init_start).count() / 1000.0;

    cout << "Starting optimized Pareto optimization..." << endl;

    // メインループ
    while (generation < maxGeneration) {
        auto gen_start = chrono::high_resolution_clock::now();

        cout << "Generation " << generation << "..." << endl;

        // 感染シミュレーションの時間測定
        auto infection_start = chrono::high_resolution_clock::now();

        vector<double> individual_times;  // 各個体の実行時間を記録

        // 【最適化ポイント】感染シミュレーション（lattice再利用版）
        #pragma omp parallel for
        for (int i = 0; i < populationSize; ++i) {
            auto individual_start = chrono::high_resolution_clock::now();

            Infection infection;
            // latticeは既に初期化済みなので、rewiring only版を使用
            infection.infection_part_optimized(
                population[i].Ith_in,
                population[i].Ith_out,
                population[i].lockdown_percentage
            );
            population[i].infection_peak_infected = infection.Peak_Infected;
            population[i].infection_fes = infection.FES;
            population[i].infection_control_day = infection.control_day;

            auto individual_end = chrono::high_resolution_clock::now();
            double individual_time = chrono::duration_cast<chrono::milliseconds>(individual_end - individual_start).count() / 1000.0;
            individual_times.push_back(individual_time);
        }

        // 個体別実行時間の統計計算
        if (!individual_times.empty()) {
            currentGenProf.individual_infection_avg_time = accumulate(individual_times.begin(), individual_times.end(), 0.0) / individual_times.size();
            currentGenProf.individual_infection_max_time = *max_element(individual_times.begin(), individual_times.end());
            currentGenProf.individual_infection_min_time = *min_element(individual_times.begin(), individual_times.end());
        }

        auto infection_end = chrono::high_resolution_clock::now();
        currentGenProf.infection_simulation_time = chrono::duration_cast<chrono::milliseconds>(infection_end - infection_start).count() / 1000.0;

        // 目的関数の評価の時間測定
        auto eval_start = chrono::high_resolution_clock::now();
        for (int i = 0; i < populationSize; ++i) {
            evaluateObjectives(population[i]);
        }
        auto eval_end = chrono::high_resolution_clock::now();
        currentGenProf.evaluation_time = chrono::duration_cast<chrono::milliseconds>(eval_end - eval_start).count() / 1000.0;

        // 非支配ソートの時間測定
        auto sort_start = chrono::high_resolution_clock::now();
        vector<vector<int>> fronts;
        fronts.reserve(populationSize);
        fastNonDominatedSort(population, fronts);
        auto sort_end = chrono::high_resolution_clock::now();
        currentGenProf.non_dominated_sort_time = chrono::duration_cast<chrono::milliseconds>(sort_end - sort_start).count() / 1000.0;

        // 混雑距離計算の時間測定
        auto crowd_start = chrono::high_resolution_clock::now();
        for (const auto& front : fronts) {
            calculateCrowdingDistance(population, front);
        }
        auto crowd_end = chrono::high_resolution_clock::now();
        currentGenProf.crowding_distance_time = chrono::duration_cast<chrono::milliseconds>(crowd_end - crowd_start).count() / 1000.0;

        // 進捗表示（最適化版）
        cout << "  === OPTIMIZED Timing ====" << endl;
        cout << "  Infection (Rewiring Only): " << currentGenProf.infection_simulation_time << "s" << endl;
        cout << "    - Avg per individual: " << currentGenProf.individual_infection_avg_time << "s" << endl;
        if (generation == 0) {
            cout << "    - Lattice pre-generation saved: ~" << lattice_init_time << "s per generation" << endl;
            cout << "    - Estimated speedup: ~" << (lattice_init_time / currentGenProf.individual_infection_avg_time) << "x per individual" << endl;
        }
        cout << "  Non-dominated Sort: " << currentGenProf.non_dominated_sort_time << "s" << endl;
        cout << "  Crowding Distance: " << currentGenProf.crowding_distance_time << "s" << endl;
        cout << "  =========================" << endl;

        // 各世代の詳細データを保存
        auto file_io_start = chrono::high_resolution_clock::now();
        string file2 = resultDir + "/generation=" + to_string(generation) + "_optimized.csv";
        ofstream ofs2(file2);
        if (ofs2.is_open()) {
            ofs2 << "Ith_in,Ith_out,lockdown_percentage,Peak,FES,Control_day,Objective1,Objective2,Objective3,Rank,CrowdingDistance" << endl;
            for (int i = 0; i < populationSize; ++i) {
                const auto& ind = population[i];
                ofs2 << ind.Ith_in << "," << ind.Ith_out << "," << ind.lockdown_percentage << ","
                     << ind.infection_peak_infected << "," << ind.infection_fes << "," << ind.infection_control_day << ","
                     << ind.objective1 << "," << ind.objective2 << "," << ind.objective3 << ","
                     << ind.rank << "," << ind.crowdingDistance << endl;
            }
            ofs2.close();
        }
        auto file_io_end = chrono::high_resolution_clock::now();
        currentGenProf.file_io_time = chrono::duration_cast<chrono::milliseconds>(file_io_end - file_io_start).count() / 1000.0;

        // 最大世代数に達したら終了
        if (generation >= maxGeneration - 1) {
            auto gen_end = chrono::high_resolution_clock::now();
            currentGenProf.total_generation_time = chrono::duration_cast<chrono::milliseconds>(gen_end - gen_start).count() / 1000.0;
            allGenerationsProfiling.push_back(currentGenProf);
            break;
        }

        // 遺伝的操作（トーナメント選択、交叉、突然変異）
        auto tournament_start = chrono::high_resolution_clock::now();
        vector<ParetoIndividual> newPopulation;
        tournamentSelection(population, newPopulation);
        auto tournament_end = chrono::high_resolution_clock::now();
        currentGenProf.tournament_selection_time = chrono::duration_cast<chrono::milliseconds>(tournament_end - tournament_start).count() / 1000.0;

        auto crossover_start = chrono::high_resolution_clock::now();
        crossover(newPopulation);
        auto crossover_end = chrono::high_resolution_clock::now();
        currentGenProf.crossover_time = chrono::duration_cast<chrono::milliseconds>(crossover_end - crossover_start).count() / 1000.0;

        auto mutation_start = chrono::high_resolution_clock::now();
        mutate(newPopulation);
        auto mutation_end = chrono::high_resolution_clock::now();
        currentGenProf.mutation_time = chrono::duration_cast<chrono::milliseconds>(mutation_end - mutation_start).count() / 1000.0;

        population = std::move(newPopulation);

        auto gen_end = chrono::high_resolution_clock::now();
        currentGenProf.total_generation_time = chrono::duration_cast<chrono::milliseconds>(gen_end - gen_start).count() / 1000.0;

        allGenerationsProfiling.push_back(currentGenProf);
        currentGenProf = ProfilingData(); // リセット

        ++generation;
    }

    // 最終結果の保存（パレートフロント）
    string final_file = resultDir + "/final_pareto_front_optimized.csv";
    ofstream final_ofs(final_file);
    if (final_ofs.is_open()) {
        final_ofs << "Ith_in,Ith_out,lockdown_percentage,Peak,FES,Control_day,Objective1,Objective2,Objective3" << endl;
        for (int i = 0; i < populationSize; ++i) {
            if (population[i].rank == 0) { // パレートフロントのみ
                const auto& ind = population[i];
                final_ofs << ind.Ith_in << "," << ind.Ith_out << "," << ind.lockdown_percentage << ","
                         << ind.infection_peak_infected << "," << ind.infection_fes << "," << ind.infection_control_day << ","
                         << ind.objective1 << "," << ind.objective2 << "," << ind.objective3 << endl;
            }
        }
        final_ofs.close();
        cout << "Final optimized Pareto front saved to: " << final_file << endl;
    }

    // プロファイリング結果の出力
    outputProfilingResults();

    delete random;
    cout << "Optimized Pareto optimization completed!" << endl;
}

// CSVファイルから個体群を読み込む関数（詳細版）
void Calculation::loadPopulationFromCSV(const string& filename, vector<ParetoIndividual>& population) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Cannot open file " << filename << endl;
        return;
    }

    string line;
    // ヘッダーをスキップ
    getline(file, line);

    population.clear();
    population.reserve(populationSize);

    while (getline(file, line)) {
        stringstream ss(line);
        string token;
        vector<string> values;

        // カンマ区切りでパース
        while (getline(ss, token, ',')) {
            values.push_back(token);
        }

        if (values.size() >= 13) {
            double Ith_in = stod(values[0]);
            double Ith_out = stod(values[1]);
            double lockdown_percentage = stod(values[2]);

            ParetoIndividual ind(Ith_in, Ith_out, lockdown_percentage);
            ind.infection_peak_infected = stod(values[3]);
            ind.infection_fes = stod(values[4]);
            ind.infection_control_day = stod(values[5]);
            ind.objective1 = stod(values[6]);
            ind.objective2 = stod(values[7]);
            ind.objective3 = stod(values[8]);
            ind.rank = stoi(values[9]);
            ind.crowdingDistance = stod(values[10]);

            population.push_back(ind);
        }
    }

    file.close();
    cout << "Loaded " << population.size() << " individuals from " << filename << endl;
}

// 計算を途中から再開する関数
void Calculation::resumeGA(int resumeGeneration) {
    random = new Random();
    vector<ParetoIndividual> population;

    // 指定した世代のファイルから個体群を読み込み
    string resumeFile = resultDir + "/generation=" + to_string(resumeGeneration) + ".csv";
    cout << "Resuming from generation " << resumeGeneration << "..." << endl;
    cout << "Loading population from: " << resumeFile << endl;

    loadPopulationFromCSV(resumeFile, population);

    if (population.size() != populationSize) {
        cerr << "Error: Population size mismatch. Expected " << populationSize
             << ", got " << population.size() << endl;
        delete random;
        return;
    }

    cout << "Resuming Pareto optimization from generation " << resumeGeneration + 1 << "..." << endl;

    // 次世代から開始
    int generation = resumeGeneration + 1;

    // メインループ
    while (generation < maxGeneration) {
        auto gen_start = chrono::high_resolution_clock::now();

        cout << "Generation " << generation << "..." << endl;

        // 次世代の生成
        auto tournament_start = chrono::high_resolution_clock::now();
        vector<ParetoIndividual> newPopulation;
        tournamentSelection(population, newPopulation);
        auto tournament_end = chrono::high_resolution_clock::now();
        currentGenProf.tournament_selection_time = chrono::duration_cast<chrono::milliseconds>(tournament_end - tournament_start).count() / 1000.0;

        auto crossover_start = chrono::high_resolution_clock::now();
        crossover(newPopulation);
        auto crossover_end = chrono::high_resolution_clock::now();
        currentGenProf.crossover_time = chrono::duration_cast<chrono::milliseconds>(crossover_end - crossover_start).count() / 1000.0;

        auto mutation_start = chrono::high_resolution_clock::now();
        mutate(newPopulation);
        auto mutation_end = chrono::high_resolution_clock::now();
        currentGenProf.mutation_time = chrono::duration_cast<chrono::milliseconds>(mutation_end - mutation_start).count() / 1000.0;

        // 新しい個体群で感染シミュレーション
        auto infection_start = chrono::high_resolution_clock::now();
        // #pragma omp parallel for
        for (int i = 0; i < populationSize; ++i) {
            Infection infection;
            infection.infection_part(
                newPopulation[i].Ith_in,
                newPopulation[i].Ith_out,
                newPopulation[i].lockdown_percentage
            );
            newPopulation[i].infection_peak_infected = infection.Peak_Infected;
            newPopulation[i].infection_fes = infection.FES;
            newPopulation[i].infection_control_day = infection.control_day;
        }
        auto infection_end = chrono::high_resolution_clock::now();
        currentGenProf.infection_simulation_time = chrono::duration_cast<chrono::milliseconds>(infection_end - infection_start).count() / 1000.0;

        // 目的関数の評価
        auto eval_start = chrono::high_resolution_clock::now();
        for (int i = 0; i < populationSize; ++i) {
            evaluateObjectives(newPopulation[i]);
        }
        auto eval_end = chrono::high_resolution_clock::now();
        currentGenProf.evaluation_time = chrono::duration_cast<chrono::milliseconds>(eval_end - eval_start).count() / 1000.0;

        // 非支配ソートと混雑距離計算
        auto sort_start = chrono::high_resolution_clock::now();
        vector<vector<int>> fronts;
        fronts.reserve(populationSize);
        fastNonDominatedSort(newPopulation, fronts);
        auto sort_end = chrono::high_resolution_clock::now();
        currentGenProf.non_dominated_sort_time = chrono::duration_cast<chrono::milliseconds>(sort_end - sort_start).count() / 1000.0;

        auto crowd_start = chrono::high_resolution_clock::now();
        for (const auto& front : fronts) {
            calculateCrowdingDistance(newPopulation, front);
        }
        auto crowd_end = chrono::high_resolution_clock::now();
        currentGenProf.crowding_distance_time = chrono::duration_cast<chrono::milliseconds>(crowd_end - crowd_start).count() / 1000.0;

        // 進捗表示
        if (!fronts.empty()) {
            cout << "  Front 0 size: " << fronts[0].size() << ", Total fronts: " << fronts.size() << endl;
        }

        // 各世代の詳細データを保存
        string file2 = resultDir + "/generation=" + to_string(generation) + ".csv";
        ofstream ofs2(file2);
        if (ofs2.is_open()) {
            ofs2 << "Ith_in,Ith_out,lockdown_percentage,Peak,FES,Control_day,Objective1,Objective2,Objective3,Rank,CrowdingDistance" << endl;
            for (int i = 0; i < populationSize; ++i) {
                const auto& ind = newPopulation[i];
                ofs2 << ind.Ith_in << "," << ind.Ith_out << "," << ind.lockdown_percentage << ","
                     << ind.infection_peak_infected << "," << ind.infection_fes << "," << ind.infection_control_day << ","
                     << ind.objective1 << "," << ind.objective2 << "," << ind.objective3 << ","
                     << ind.rank << "," << ind.crowdingDistance << endl;
            }
            ofs2.close();
        }

        // 個体群を更新
        population = std::move(newPopulation);

        auto gen_end = chrono::high_resolution_clock::now();
        currentGenProf.total_generation_time = chrono::duration_cast<chrono::milliseconds>(gen_end - gen_start).count() / 1000.0;

        cout << "  Profiling - Infection: " << currentGenProf.infection_simulation_time
             << "s, Sort: " << currentGenProf.non_dominated_sort_time
             << "s, Selection: " << currentGenProf.tournament_selection_time
             << "s, Total: " << currentGenProf.total_generation_time << "s" << endl;

        allGenerationsProfiling.push_back(currentGenProf);
        currentGenProf = ProfilingData();

        ++generation;
    }

    // プロファイリング結果の出力
    outputProfilingResults();

    delete random;
    cout << "Resumed Pareto optimization completed!" << endl;
}

// GAクラスに再開用の便利関数を追加
void Calculation::autoResumeGA() {
    // 最後に出力された世代を自動検出
    int lastGeneration = -1;
    for (int gen = 0; gen < maxGeneration; ++gen) {
        string filename = resultDir + "/generation=" + to_string(gen) + ".csv";
        ifstream file(filename);
        if (file.good()) {
            lastGeneration = gen;
        }
        file.close();
    }

    if (lastGeneration >= 0) {
        cout << "Found data up to generation " << lastGeneration << endl;
        if (lastGeneration < maxGeneration - 1) {
            resumeGA(lastGeneration);
        } else {
            cout << "All generations already completed!" << endl;
        }
    } else {
        cout << "No previous generation data found. Starting from beginning..." << endl;
        GA();  // 通常のGAを実行
    }
}
