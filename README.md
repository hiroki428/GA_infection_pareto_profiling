# GA Pareto Optimization - Profiling Version

> **アーカイブ**: [GA_infection_pareto](https://github.com/hiroki428/GA_infection_pareto)のボトルネック調査用に作成したプロファイリング版。GA_infection_pareto自体の開発はSIRS化した[SIRS_NSGA](https://github.com/hiroki428/SIRS_NSGA)に引き継いでおり、本リポジトリでの開発も完了(終了)している。

このディレクトリは、遺伝的アルゴリズム（GA）による感染症制御パラメータの多目的最適化において、各処理段階の実行時間を詳細に測定するプロファイリング版です。

## 目的

律速となる処理を特定し、パフォーマンス改善のボトルネックを見つけることが目的です。

## 測定される処理段階

1. **初期集団の生成** (Initialization)
2. **感染症シミュレーション** (Infection Simulation) - 通常最も時間がかかる
3. **目的関数の評価** (Evaluation)
4. **非支配ソート** (Non-dominated Sort) - NSGA-IIのコア処理
5. **混雑距離の計算** (Crowding Distance)
6. **トーナメント選択** (Tournament Selection)
7. **交叉** (Crossover)
8. **突然変異** (Mutation)
9. **各世代の合計時間** (Total Generation Time)

## ファイル構成

```
GA_pareto_profiling/
├── src/
│   ├── source.cpp         # メイン関数（プロファイリング対応）
│   ├── calculation.cpp    # GA処理（プロファイリング機能付き）
│   ├── calculation.hpp    # GA処理のヘッダー
│   ├── globals.hpp        # グローバル変数とプロファイリング構造体
│   ├── globals.cpp        # グローバル変数の定義
│   ├── infection.cpp      # 感染症シミュレーション
│   ├── infection.hpp      # 感染症シミュレーションのヘッダー
│   ├── agent.cpp          # エージェント処理
│   ├── agent.hpp          # エージェントのヘッダー
│   ├── smallworld.cpp     # スモールワールドネットワーク
│   ├── smallworld.hpp     # スモールワールドネットワークのヘッダー
│   ├── random.cpp         # 乱数生成
│   └── random.hpp         # 乱数生成のヘッダー
├── Makefile              # ビルド用Makefile
├── README.md             # このファイル
└── Result_profiling/     # 結果出力ディレクトリ（実行時に作成）

```

## 使用方法

### 1. ビルド
```bash
make all
```

### 2. 実行
```bash
make run
```

### 3. プロファイリング結果の確認
```bash
make check-results
```

### 4. 小規模テスト（開発・デバッグ用）
```bash
make test
```

### 5. クリーンアップ
```bash
make clean
```

## 出力ファイル

実行後、`Result_profiling/` ディレクトリに以下のファイルが生成されます：

### プロファイリング関連
- `profiling_results.csv` - 各世代の詳細な実行時間データ
- `profiling_statistics.txt` - プロファイリング結果の統計情報
- `config.txt` - 実行時の設定情報
- `finish_time.txt` - 実行完了時刻と総実行時間

### GA結果関連
- `generation=X.csv` - 各世代の個体データ（X=0,1,2,...）
- `final_pareto_front.csv` - 最終的なパレートフロント

## プロファイリング結果の見方

### CSV形式（profiling_results.csv）
各行が1世代を表し、以下の列があります：
- Generation: 世代番号
- Initialization: 初期化時間（秒）
- InfectionSimulation: 感染シミュレーション時間（秒）
- Evaluation: 評価時間（秒）
- NonDominatedSort: 非支配ソート時間（秒）
- CrowdingDistance: 混雑距離計算時間（秒）
- TournamentSelection: トーナメント選択時間（秒）
- Crossover: 交叉時間（秒）
- Mutation: 突然変異時間（秒）
- TotalGeneration: 世代全体の実行時間（秒）

### 統計情報（profiling_statistics.txt）
- 各処理の総実行時間
- 各処理の世代あたり平均実行時間

## パラメータ設定

`src/globals.cpp` で主要パラメータを変更できます：

```cpp
const int maxGeneration = 100;     // 最大世代数
const int populationSize = 1000;   // 個体数
const int episode = 100;           // 感染シミュレーションの試行回数
```

## 期待される結果

通常、以下の順序で実行時間が長くなることが予想されます：

1. **感染シミュレーション** - 最も時間がかかる（全体の80-90%）
2. **非支配ソート** - 個体数の増加に伴い時間が増加
3. **混雑距離計算** - パレートフロントのサイズに依存
4. その他の遺伝的操作 - 比較的短時間

## トラブルシューティング

### コンパイルエラー
- OpenMPが利用できない場合、Makefileの`-fopenmp`を削除
- C++17対応コンパイラが必要

### 実行時エラー
- メモリ不足の場合、populationSizeやepisodeを削減
- 並列実行でエラーが出る場合、OpenMPを無効化

### プロファイリング結果が出力されない
- Result_profilingディレクトリの書き込み権限を確認
- ディスク容量を確認

## 性能改善のヒント

プロファイリング結果を基に、以下の最適化を検討できます：

1. **感染シミュレーション**が律速の場合：
   - 並列化の改善
   - アルゴリズムの最適化
   - episode数の調整

2. **非支配ソート**が律速の場合：
   - 効率的なソートアルゴリズムの採用
   - 個体数の調整

3. **その他の処理**が律速の場合：
   - 該当する処理の最適化を検討

## 注意事項

- プロファイリング機能により、通常版よりも若干実行時間が増加します
- 正確な測定のため、他の重い処理は同時に実行しないでください
- 結果は実行環境（CPU、メモリ、並列度など）に依存します
