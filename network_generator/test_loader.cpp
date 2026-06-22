#include <iostream>
#include <vector>
#include <chrono>
#include <climits>
#include "network_loader.hpp"

using namespace std;

int main() {
    cout << "=== Binary Network Loader Test ===" << endl;

    NetworkLoader loader("./networks", 1000);

    // 利用可能なネットワーク数を確認
    int availableCount = loader.getAvailableNetworkCount();
    cout << "Available networks: " << availableCount << endl;

    if (availableCount == 0) {
        cout << "No networks found. Please run 'make generate' first." << endl;
        return 1;
    }

    // 最初のネットワークを読み込みテスト
    vector<vector<int>> neighbors;
    int N, k;
    double p;
    bool isLoop;

    auto loadStart = chrono::high_resolution_clock::now();
    bool success = loader.loadNetwork(0, neighbors, N, k, p, isLoop);
    auto loadEnd = chrono::high_resolution_clock::now();

    double loadTime = chrono::duration_cast<chrono::microseconds>(loadEnd - loadStart).count() / 1000.0;

    if (success) {
        cout << "Network 0 loaded successfully!" << endl;
        cout << "Parameters: N=" << N << ", k=" << k << ", p=" << p << ", isLoop=" << isLoop << endl;
        cout << "Load time: " << loadTime << "ms" << endl;

        // 統計計算
        int totalEdges = 0;
        int minDegree = INT_MAX;
        int maxDegree = 0;

        for (int i = 0; i < N; ++i) {
            int degree = neighbors[i].size();
            totalEdges += degree;
            minDegree = min(minDegree, degree);
            maxDegree = max(maxDegree, degree);
        }

        totalEdges /= 2; // 無向グラフ
        double avgDegree = (double)totalEdges * 2 / N;

        cout << "Network statistics:" << endl;
        cout << "  Total edges: " << totalEdges << endl;
        cout << "  Degree range: " << minDegree << " - " << maxDegree << endl;
        cout << "  Average degree: " << avgDegree << endl;

        // ランダム読み込みテスト
        cout << "\nTesting random network loading..." << endl;
        auto randomStart = chrono::high_resolution_clock::now();

        for (int i = 0; i < 10; ++i) {
            vector<vector<int>> randomNeighbors;
            int rN, rk;
            double rp;
            bool rIsLoop;

            if (loader.loadRandomNetwork(randomNeighbors, rN, rk, rp, rIsLoop, i)) {
                cout << "Random network " << i << " loaded (size: " << randomNeighbors.size() << ")" << endl;
            }
        }

        auto randomEnd = chrono::high_resolution_clock::now();
        double randomTime = chrono::duration_cast<chrono::milliseconds>(randomEnd - randomStart).count();

        cout << "10 random networks loaded in: " << randomTime << "ms" << endl;
        cout << "Average load time per network: " << randomTime / 10 << "ms" << endl;

    } else {
        cout << "Failed to load network 0" << endl;
        return 1;
    }

    cout << "\n=== Binary Network Loader Test Completed ===" << endl;
    return 0;
}
