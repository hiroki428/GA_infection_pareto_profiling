#include "smallworld.hpp"
#include "random.hpp"
#include <iostream>
#include <vector>

using namespace std;

vector<vector<int> >createSW::creatingLattice(int N, int k, bool isLoop) { // latticeを作れるか判定
    int length = int(sqrt(N));
    if (length * length != N) {
        cout << "ERROR createSmallWorld" << endl;
        cout << "N is not a squared integer" << endl;
        exit(EXIT_SUCCESS);
    } else if (N < k) {
        cout << "k is larger than N, so You need to increase Number of N or decrease Number of k" << endl;
        exit(EXIT_SUCCESS);
    }
    // N,kに応じて生成Latticeを生成
    //cout << "Creating Lattice" << endl;//デバッグ
    return connectEachNeighbor(N, length, k, isLoop);
}

vector<vector<int> > createSW::connectEachNeighbor(int N, int length, int k, bool isLoop) {
    vector<vector<int> > graph(N);
    vector<vector<nodeInfo> > neighborList;
    // 各nodeに於いて仮想面を張るのがここ,高速化するならここ
    neighborList = createGraph(N, length, k, isLoop);
    SmallWorld sw(N);
    coordinate cur, nei;
    for (int n = 0; n < N; ++n) {
        cur.x = n % N; // 現在ノードの座標
        cur.y = n / N;
        // 距離、角度、IDの順番でsort、自作structなので比較用にlambda式を使用
        sort(neighborList[n].begin(), neighborList[n].end(), [](const nodeInfo &fr, const nodeInfo &se) {
            if (fr.distance != se.distance) return fr.distance < se.distance;
            else if (fr.arg != se.arg) return fr.arg < se.arg;
            else return fr.to < se.to;
            });
        for (int node = 0; node < k; ++node) {
            int connectedNode = neighborList[n][node].to;
            nei.x = connectedNode % N; // 隣接ノードの座標
            nei.y = connectedNode / N;
            graph[n].emplace_back(connectedNode);
            auto pr = make_pair(min(n, connectedNode), max(n, connectedNode));
            sw.neighborList[n].insert(connectedNode);
            sw.newEdges.insert(pr); // 同上
        }
        sort(graph[n].begin(), graph[n].end());
    }
    vector<pair<int, int> > edge;
    for (auto &e : sw.newEdges) edge.emplace_back(e);
    sw.Edges = edge;
    dict[make_pair(k, isLoop)] = sw;
    return graph;
}

vector<vector<nodeInfo> > createSW::createGraph(int N, int length, int k, bool isLoop) {
    vector<vector<nodeInfo> > graph(N);
    coordinate position;
    int dist = 1;
    int _n = 3;
    while (_n * _n < k) {
        _n += 2;
        dist++;
    }
    for (int n = 0; n < N; ++n) {
        int cnt = 0;
        position.x = n % length; // 座標の計算
        position.y = n / length;
        coordinate next;
        nodeInfo Info;
        for (int dx = -dist; dx <= dist; ++dx) for (int dy = -dist; dy <= dist; ++dy) {
            if (dx == 0 && dy == 0) continue;
            next.x = position.x + dx;
            next.y = position.y + dy;
            if (next.x < 0) next.x += length; // 境界内に戻す操作
            else if (next.x >= length) next.x -= length;
            if (next.y < 0) next.y += length;
            else if (next.y >= length) next.y -= length;
            int to = next.x + next.y * length;
            double pi = atan(1) * 4;
            double arg = atan2(dy, dx) * 180 / pi;
            // 20220401 角度判定を変更
            if (dx <= 0 && dy < 0) arg = abs(arg + 90);
            else if (dx < 0 && dy >= 0) arg = 180 - arg;
            else if (dx >= 0 && dy > 0) arg = 90 - arg;
            else if (dx > 0 && dy <= 0) arg = abs(arg);
            int d = dx * dx + dy * dy;
            Info.setValue(d, arg, to);
            graph[n].emplace_back(Info);
        }
    }
    return graph;
}

bool createSW::Evaluator(int pickedNode, int notChosen, int newNode, vector<vector<int> > &reference, SmallWorld &sw) { // 接続の判定
    if (newNode == pickedNode) return false; // 自己ループ
    else if (newNode == notChosen) return false; // 元のノードと再接続
    else if (binary_search(reference[pickedNode].begin(), reference[pickedNode].end(), newNode)) return false; // 既接続
    else if (sw.newEdges.find( make_pair(min(pickedNode, newNode), max(pickedNode, newNode))) != sw.newEdges.end()) return false;
    else return true;
}

vector<vector<int> > createSW::creatingSW(int k, double p, bool isLoop, vector<vector<int> > &reference) {
    int reconnectedEdge = 0;
    int N = reference.size();

    auto pr = make_pair(k, isLoop);

    SmallWorld smallworld;

    if (dict.find(pr) == dict.end()) {

        cerr << "Cash error. Basic information of average edge = " << k << " is Not found. " << endl;
        cerr << "You must Initialize each Lattice network by using creating Lattice function." << endl;

        exit(true);
    }
    else smallworld = dict[pr];
    int NumofEdges = smallworld.Edges.size();
    Random *random;
    random = new Random();

    while ((double)reconnectedEdge / NumofEdges < p) { // 再接続
        int len = smallworld.Edges.size() - 1;
        int picker = random->random(len);
        auto picked = smallworld.Edges[picker];
        auto [pickedNode, notChosen] = picked;

        // 選んだ辺が双方
        if (smallworld.neighborList[pickedNode].size() == 1 && smallworld.neighborList[notChosen].size() == 1) continue;
        if (random->random(1.0) < 0.5) swap(pickedNode, notChosen);
        if (smallworld.neighborList[notChosen].size() == 1) swap(pickedNode, notChosen);
        iter_swap(smallworld.Edges.begin() + picker, smallworld.Edges.end() - 1);

        smallworld.Edges.pop_back();

        int &&newNode = -1;
        do {
            newNode = random->random(N - 1);
        } while (!Evaluator(pickedNode, notChosen, newNode, reference, smallworld));

        smallworld.newEdges.erase(picked);
        smallworld.newEdges.insert(make_pair( min(pickedNode, newNode), max(pickedNode, newNode)));
        smallworld.neighborList[pickedNode].insert(newNode); smallworld.neighborList[newNode].insert(pickedNode);
        smallworld.neighborList[notChosen].erase(pickedNode);
        ++reconnectedEdge;
    }

    vector<vector<int> > retVec(N);
    for (auto &&[from, to] : smallworld.newEdges) {
        retVec[from].emplace_back(to);
        retVec[to].emplace_back(from);
    }

    //cout << "Creating SmallWorld" << endl;//デバッグ

    delete random;
    return retVec;
}
