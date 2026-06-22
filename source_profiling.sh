#!/bin/bash
#PJM -L "rscgrp=a-batch"
#PJM -L "vnode=1"
#PJM -L "vnode-core=120"
#PJM -L "elapse=1:00:00"
#PJM -j
#PJM -X
#PJM -N "GA_Pareto_Profiling_Light"

module load intel
export OMP_NUM_THREADS=120

cd $PJM_O_WORKDIR

echo "=== GA Pareto Optimization with Profiling Start ==="
echo "Start Time: $(date)"
echo "OpenMP Threads: $OMP_NUM_THREADS"

# 結果ディレクトリ作成
mkdir -p ./Result_profiling

# プロファイリング版GA実行
echo "Running profiling version..."
time ./a.out

echo "End Time: $(date)"
echo "=== GA Pareto Optimization with Profiling End ==="

# プロファイリング結果の確認
echo ""
echo "=== Profiling Results Summary ==="
if [ -f "./Result_profiling/detailed_profiling_statistics.txt" ]; then
    echo "Profiling statistics found:"
    head -50 "./Result_profiling/detailed_profiling_statistics.txt"
else
    echo "No profiling statistics found."
fi

echo ""
echo "=== Generated Files ==="
ls -la ./Result_profiling/
