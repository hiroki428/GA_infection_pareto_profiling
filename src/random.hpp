#ifndef RANDOM_HPP
#define RANDOM_HPP
#include <bits/stdc++.h>
#include <random>

class Random {
public:
    Random();
    int create_int_rand(int xmin, int xmax);
    double create_double_rand(double xmin, double xmax);
    int random(int N);
    int random(int Nmin, int Nmax);
    double random(double D);
    double random(double Dmin, double Dmax);

private:
    std::mt19937 mt;
};

#endif	//RANDOM_HPP
