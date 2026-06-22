#pragma once
#include <bits/stdc++.h>
#include <unordered_set>
#include <vector>

struct nodeInfo {
    int distance;
    double arg;
    int to;
    nodeInfo setValue(int distance, double arg, int to) {
        this->distance = distance;
        this->arg = arg;
        this->to = to;
        return *this;
    }
};

class SmallWorld {
public:
    std::vector<std::pair<int, int> > Edges; //Latticeでもともと存在する辺を管理。こいつから辺を乱択してsmallworldを生成する。
    std::set<std::pair<int, int> > newEdges; //実際smallworldになる辺を管理。p=0の時はEdgesと一緒。
    std::vector<std::unordered_set<int> > neighborList; //あるnodeの近傍を管理。多重辺や自己ループの管理に便利。
    int filename;
    SmallWorld(int N) { neighborList.resize(N); }
    SmallWorld() {};
};
struct coordinate { //座標
    int x;
    int y;
};

struct position {
    int nodeName;
    int distance;
};

struct createSW {
    std::vector<std::vector<int> > creatingLattice(int N, int k, bool isLoop);
    std::vector<std::vector<nodeInfo> > createGraph(int N, int length, int k, bool isLoop);
    std::vector<std::vector<int> > connectEachNeighbor(int N, int length, int k, bool isLoop);
    std::vector<std::vector<int> > creatingSW(int k, double p, bool isLoop, std::vector<std::vector<int> >& reference);
    bool Evaluator(int pickedNode, int notChosen, int newNode, std::vector<std::vector<int> >& reference, SmallWorld& sw);
    std::map<std::pair<int, bool>, SmallWorld> dict;
};
