#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>

// 既存のクラスをインクルード
#include "/Users/katohiroki/Documents/Labo/VScode/Code/Kato_2025/VerChange/src/smallworld.hpp"

using namespace std;

class NetworkGenerator {
private:
    int N;           // ノード数
    int k;           // 近隣接続数
    double p;        // 再配線確率
    bool isLoop;     // ループ構造
    int numNetworks; // 生成するネットワーク数
    string outputDir; // 出力ディレクトリ

public:
    NetworkGenerator(int N, int k, double p, bool isLoop, int numNetworks, const string& outputDir)
        : N(N), k(k), p(p), isLoop(isLoop), numNetworks(numNetworks), outputDir(outputDir) {}

    // 単一ネットワークを生成してファイルに保存
    void generateAndSaveNetwork(int networkId) {
        createSW sw;

        // ネットワーク生成
        vector<vector<int>> reference(N);
        reference = sw.creatingLattice(N, k, isLoop);
        vector<vector<int>> neighbors = sw.creatingSW(k, p, isLoop, reference);

        // ファイル名生成（バイナリファイル用）
        stringstream filename;
        filename << outputDir << "/network_" << setfill('0') << setw(4) << networkId << ".bin";

        // ファイルに保存
        saveNetworkToFile(neighbors, filename.str(), networkId);

        // メモリクリア
        reference.clear();
        neighbors.clear();
    }

    // ネットワークをバイナリファイルに保存
    void saveNetworkToFile(const vector<vector<int>>& neighbors, const string& filename, int networkId) {
        ofstream ofs(filename, ios::binary);

        if (!ofs.is_open()) {
            cerr << "Error: Cannot create file " << filename << endl;
            return;
        }

        // ヘッダー情報をバイナリ形式で保存
        // ネットワークID
        ofs.write(reinterpret_cast<const char*>(&networkId), sizeof(int));
        // パラメータ (N, k, p, isLoop)
        ofs.write(reinterpret_cast<const char*>(&N), sizeof(int));
        ofs.write(reinterpret_cast<const char*>(&k), sizeof(int));
        ofs.write(reinterpret_cast<const char*>(&p), sizeof(double));
        ofs.write(reinterpret_cast<const char*>(&isLoop), sizeof(bool));

        // 各ノードの隣接リストを保存
        for (int i = 0; i < N; ++i) {
            // 隣接ノード数を保存
            int neighborCount = neighbors[i].size();
            ofs.write(reinterpret_cast<const char*>(&neighborCount), sizeof(int));

            // 隣接ノードのIDリストを保存
            for (int neighbor : neighbors[i]) {
                ofs.write(reinterpret_cast<const char*>(&neighbor), sizeof(int));
            }
        }

        ofs.close();
    }

    // 統計情報をファイルに保存
    void saveNetworkStats(const vector<vector<int>>& neighbors, const string& filename, int networkId) {
        ofstream ofs(filename, ios::app); // 追記モード

        if (!ofs.is_open()) {
            cerr << "Error: Cannot create stats file " << filename << endl;
            return;
        }

        // 統計計算
        int totalEdges = 0;
        int minDegree = INT_MAX;
        int maxDegree = 0;
        double avgDegree = 0.0;

        for (int i = 0; i < N; ++i) {
            int degree = neighbors[i].size();
            totalEdges += degree;
            minDegree = min(minDegree, degree);
            maxDegree = max(maxDegree, degree);
            avgDegree += degree;
        }

        totalEdges /= 2; // 無向グラフなので2で割る
        avgDegree /= N;

        // 統計を保存
        ofs << networkId << "," << totalEdges << "," << minDegree << "," << maxDegree << "," << avgDegree << endl;
        ofs.close();
    }

    // メイン生成処理
    void generateAllNetworks() {
        cout << "=== Small-World Network Generator ===" << endl;
        cout << "Configuration:" << endl;
        cout << "  Nodes (N): " << N << endl;
        cout << "  Neighbors (k): " << k << endl;
        cout << "  Rewiring probability (p): " << p << endl;
        cout << "  Loop structure: " << (isLoop ? "enabled" : "disabled") << endl;
        cout << "  Number of networks: " << numNetworks << endl;
        cout << "  Output directory: " << outputDir << endl;
        cout << "=======================================" << endl;

        // 出力ディレクトリ作成（シンプルな方法）
        mkdir(outputDir.c_str(), 0755);

        // 統計ファイルのヘッダー作成
        string statsFile = outputDir + "/network_statistics.csv";
        ofstream statsOfs(statsFile);
        statsOfs << "network_id,total_edges,min_degree,max_degree,avg_degree" << endl;
        statsOfs.close();

        auto totalStart = chrono::high_resolution_clock::now();

        // ネットワーク生成ループ
        for (int i = 0; i < numNetworks; ++i) {
            auto networkStart = chrono::high_resolution_clock::now();

            generateAndSaveNetwork(i);

            auto networkEnd = chrono::high_resolution_clock::now();
            double networkTime = chrono::duration_cast<chrono::milliseconds>(networkEnd - networkStart).count() / 1000.0;

            // 進捗表示
            if ((i + 1) % 100 == 0 || i == 0) {
                double progress = ((double)(i + 1) / numNetworks) * 100.0;
                cout << "Progress: " << setw(3) << (i + 1) << "/" << numNetworks
                     << " (" << fixed << setprecision(1) << progress << "%) "
                     << "- Last network: " << networkTime << "s" << endl;
            }

            // 統計情報も保存（最初の10個だけ）
            if (i < 10) {
                createSW sw;
                vector<vector<int>> reference(N);
                reference = sw.creatingLattice(N, k, isLoop);
                vector<vector<int>> neighbors = sw.creatingSW(k, p, isLoop, reference);
                saveNetworkStats(neighbors, statsFile, i);
            }
        }

        auto totalEnd = chrono::high_resolution_clock::now();
        double totalTime = chrono::duration_cast<chrono::seconds>(totalEnd - totalStart).count();

        cout << "=======================================" << endl;
        cout << "Network generation completed!" << endl;
        cout << "Total time: " << totalTime << " seconds" << endl;
        cout << "Average time per network: " << totalTime / numNetworks << " seconds" << endl;
        cout << "Networks saved in: " << outputDir << endl;
        cout << "=======================================" << endl;
    }

    // 生成されたネットワークの検証
    void verifyNetworks() {
        cout << "Verifying generated networks..." << endl;

        int validNetworks = 0;
        int totalFiles = 0;

        // ファイル検証（バイナリファイル用）
        for (int i = 0; i < numNetworks; ++i) {
            stringstream filename;
            filename << outputDir << "/network_" << setfill('0') << setw(4) << i << ".bin";

            ifstream ifs(filename.str(), ios::binary);
            if (ifs.is_open()) {
                totalFiles++;

                // バイナリファイルの内容を簡単に検証
                int networkId, fileN, fileK;
                double fileP;
                bool fileIsLoop;

                // ヘッダー情報を読み込み
                ifs.read(reinterpret_cast<char*>(&networkId), sizeof(int));
                ifs.read(reinterpret_cast<char*>(&fileN), sizeof(int));
                ifs.read(reinterpret_cast<char*>(&fileK), sizeof(int));
                ifs.read(reinterpret_cast<char*>(&fileP), sizeof(double));
                ifs.read(reinterpret_cast<char*>(&fileIsLoop), sizeof(bool));

                // パラメータが正しいかチェック
                if (networkId == i && fileN == N && fileK == k &&
                    abs(fileP - p) < 0.001 && fileIsLoop == isLoop) {

                    // 最初のノードの隣接リストを読んでみる
                    int neighborCount;
                    ifs.read(reinterpret_cast<char*>(&neighborCount), sizeof(int));

                    if (neighborCount > 0 && neighborCount <= N) {
                        validNetworks++;
                    }
                }
                ifs.close();
            }
        }

        cout << "Verification results:" << endl;
        cout << "  Total network files: " << totalFiles << endl;
        cout << "  Valid networks: " << validNetworks << endl;
        cout << "  Success rate: " << (validNetworks * 100.0 / totalFiles) << "%" << endl;
    }
};

int main() {
    // パラメータ設定（globals.cppと同じ値）
    const int N = 10000;
    const int k = 64;
    const double p = 0.05;
    const bool isLoop = false;
    const int numNetworks = 1000;
    const string outputDir = "./networks";

    try {
        // ネットワーク生成器を作成
        NetworkGenerator generator(N, k, p, isLoop, numNetworks, outputDir);

        // ネットワーク生成実行
        generator.generateAllNetworks();

        // 検証
        generator.verifyNetworks();

        cout << "All operations completed successfully!" << endl;

    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
