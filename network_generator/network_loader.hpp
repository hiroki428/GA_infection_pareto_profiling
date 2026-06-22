#ifndef NETWORK_LOADER_HPP
#define NETWORK_LOADER_HPP

#include <vector>
#include <string>
#include <fstream>
#include <iostream>

using namespace std;

class NetworkLoader {
private:
    string networkDir;
    int totalNetworks;

public:
    NetworkLoader(const string& networkDir, int totalNetworks)
        : networkDir(networkDir), totalNetworks(totalNetworks) {}

    // バイナリファイルからネットワークを読み込み
    bool loadNetwork(int networkId, vector<vector<int>>& neighbors,
                    int& N, int& k, double& p, bool& isLoop) {

        // ファイル名生成
        string filename = networkDir + "/network_" +
                         string(4 - to_string(networkId).length(), '0') +
                         to_string(networkId) + ".bin";

        ifstream ifs(filename, ios::binary);
        if (!ifs.is_open()) {
            cerr << "Error: Cannot open network file " << filename << endl;
            return false;
        }

        // ヘッダー情報を読み込み
        int fileNetworkId;
        ifs.read(reinterpret_cast<char*>(&fileNetworkId), sizeof(int));
        ifs.read(reinterpret_cast<char*>(&N), sizeof(int));
        ifs.read(reinterpret_cast<char*>(&k), sizeof(int));
        ifs.read(reinterpret_cast<char*>(&p), sizeof(double));
        ifs.read(reinterpret_cast<char*>(&isLoop), sizeof(bool));

        // ネットワークIDが一致するかチェック
        if (fileNetworkId != networkId) {
            cerr << "Error: Network ID mismatch in file " << filename << endl;
            ifs.close();
            return false;
        }

        // 隣接リストを初期化
        neighbors.clear();
        neighbors.resize(N);

        // 各ノードの隣接リストを読み込み
        for (int i = 0; i < N; ++i) {
            int neighborCount;
            ifs.read(reinterpret_cast<char*>(&neighborCount), sizeof(int));

            neighbors[i].resize(neighborCount);
            for (int j = 0; j < neighborCount; ++j) {
                ifs.read(reinterpret_cast<char*>(&neighbors[i][j]), sizeof(int));
            }
        }

        ifs.close();
        return true;
    }

    // ランダムなネットワークを読み込み
    bool loadRandomNetwork(vector<vector<int>>& neighbors,
                          int& N, int& k, double& p, bool& isLoop,
                          int randomSeed = -1) {

        int networkId;
        if (randomSeed >= 0) {
            srand(randomSeed);
        }
        networkId = rand() % totalNetworks;

        return loadNetwork(networkId, neighbors, N, k, p, isLoop);
    }

    // ネットワークファイルの存在チェック
    bool checkNetworkExists(int networkId) {
        string filename = networkDir + "/network_" +
                         string(4 - to_string(networkId).length(), '0') +
                         to_string(networkId) + ".bin";

        ifstream ifs(filename, ios::binary);
        bool exists = ifs.is_open();
        ifs.close();
        return exists;
    }

    // 利用可能なネットワーク数を取得
    int getAvailableNetworkCount() {
        int count = 0;
        for (int i = 0; i < totalNetworks; ++i) {
            if (checkNetworkExists(i)) {
                count++;
            }
        }
        return count;
    }
};

#endif // NETWORK_LOADER_HPP
