#include "random.hpp"

// コンストラクタでstd::mt19937を初期化
Random::Random() : mt(std::random_device ()()) {}

int Random::create_int_rand(int xmin, int xmax) {
    std::uniform_int_distribution<> rd(xmin, xmax);
    return rd(mt);
}

double Random::create_double_rand(double xmin, double xmax) {
    std::uniform_real_distribution<> rd(xmin, xmax);
    return rd(mt);
}

int Random::random(int N) {
    return create_int_rand(0, N);
}

int Random::random(int Nmin, int Nmax) {
    return create_int_rand(Nmin, Nmax);
}

double Random::random(double D) {
    return create_double_rand(0.0, D);
}

double Random::random(double Dmin, double Dmax) {
    return create_double_rand(Dmin, Dmax);
}
