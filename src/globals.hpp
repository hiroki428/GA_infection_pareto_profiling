#include <bits/stdc++.h>
#pragma once

// プロファイリング用の構造体とグローバル変数
#include "profiling.hpp"

extern const int N;
extern const int k;
extern const double p;
extern const bool isLoop;
extern const int episode;
extern const double crossover_rate;
extern const double mutation_rate;

extern const double Gamma;
extern double Beta;

extern const int maxGeneration;
extern const int populationSize;

extern double Ith_in;
extern double Ith_out;
extern double lockdown_percentage;
extern const double max_Ith_in;
extern const double max_Ith_out;
extern const double max_lockdown_percentage;
extern double delta_percentage;
extern const int max_lockdowns;

extern std::string resultDir;
