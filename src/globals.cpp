#include "globals.hpp"

const int N = 10000;
const int k = 64;
const double p = 0.05;
const bool isLoop = false;
const int episode = 1;
const double crossover_rate = 0.8; // Œğ³—¦
const double mutation_rate = 0.1; // “Ë‘R•ÏˆÙ—¦

const double Gamma = 1.0 / 3.0;
double Beta = 2.5 * Gamma / k;

const int maxGeneration = 3;
const int populationSize = 100;

const double max_Ith_in = 0.20;//0.2~0.25‚­‚ç‚¢‚ª‚¢‚¢‚Ì‚Å‚ÍH
//const double max_Ith_out = 0.2;
const double max_lockdown_percentage = 1;
//double delta_percentage = lockdown_percentage;
const int max_lockdowns = 1;

std::string resultDir = "./Result_profiling";
// const std::string resultDir = "/Users/katohiroki/Documents/Labo/VScode/Code/Kato_2025/VerChange/Result";
