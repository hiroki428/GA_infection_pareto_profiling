#pragma once
#include "infection.hpp"
#include "random.hpp"
#include <vector>

using namespace std;

class Individual {
public:
    double Ith_in;
    double Ith_out;
    double lockdown_percentage;
    double fitness;  // 単目的用（将来的に削除予定）

    double infection_day;
    double infection_control_day;
    double infection_peak_infected;
    double infection_fes;

    Individual(double in, double out, double k)
        : Ith_in(in), Ith_out(out), lockdown_percentage(k), fitness(0.0),
          infection_day(0.0), infection_control_day(0.0),
          infection_peak_infected(0.0), infection_fes(0.0) {}
};

// パレート最適化用の拡張個体クラス
class ParetoIndividual : public Individual {
public:
    // 目的関数値
    double objective1;  // Peak (最小化)
    double objective2;  // FES (最小化)
    double objective3;  // Burden (最小化)

    // NSGA-II用の属性
    int dominationCount;    // この個体を支配する個体の数
    vector<int> dominatedSolutions;  // この個体が支配する個体のインデックス
    int rank;              // パレートランク (0が最良)
    double crowdingDistance; // 混雑距離

    ParetoIndividual(double in, double out, double k)
        : Individual(in, out, k), objective1(0.0), objective2(0.0), objective3(0.0), dominationCount(0), rank(0), crowdingDistance(0.0) {}

    // コピーコンストラクタ
    ParetoIndividual(const Individual& ind)
        : Individual(ind.Ith_in, ind.Ith_out, ind.lockdown_percentage), objective1(0.0), objective2(0.0), objective3(0.0), dominationCount(0), rank(0), crowdingDistance(0.0) {
        this->infection_day = ind.infection_day;
        this->infection_control_day = ind.infection_control_day;
        this->infection_peak_infected = ind.infection_peak_infected;
        this->infection_fes = ind.infection_fes;
    }
};

class Calculation {
public:
    Infection* infection;
    vector<ParetoIndividual> population;  // パレート個体用に変更
    vector<ParetoIndividual> newPopulation;

    // パレート最適化用の関数
    void evaluateObjectives(ParetoIndividual& individual);
    void fastNonDominatedSort(vector<ParetoIndividual>& population, vector<vector<int>>& fronts);
    void calculateCrowdingDistance(vector<ParetoIndividual>& population, const vector<int>& front);
    bool dominates(const ParetoIndividual& a, const ParetoIndividual& b);
    void tournamentSelection(const vector<ParetoIndividual>& population, vector<ParetoIndividual>& newPopulation);

    // 遺伝的操作（パレート用に修正）
    void crossover(vector<ParetoIndividual>& newPopulation);
    void mutate(vector<ParetoIndividual>& newPopulation);
    void GA();
    void GA_optimized();

    // 途中再開用の新しい関数
    void loadPopulationFromCSV(const string& filename, vector<ParetoIndividual>& population);
    void resumeGA(int resumeGeneration);
    void autoResumeGA();

    // プロファイリング用の関数
    void outputProfilingResults();

    Random* random;
};
