#!/usr/bin/env bash
# Runs experiments E1 and E2 from docs/PRD.md. Run it from Terminal with other GPU-heavy apps closed.
set -euo pipefail

# Shader and model paths are relative to the repo root.
cd "$(dirname "$0")/.."

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release

model=assets/models/Sponza/Sponza.gltf
results=bench/results
mkdir -p "$results"
firstRun=true

runBench() {
    local name=$1
    shift
    if [ "$firstRun" = false ]; then
        sleep 10
    fi
    firstRun=false
    echo "== $name ==" | tee -a "$results/summary.log"
    ./build-release/ember "$model" --bench --frames 500 --out "$results/$name.csv" "$@" | tee -a "$results/summary.log"
}

# The settings take turns within each round, so slow drift such as the GPU heating up affects them all alike.
for run in 1 2 3; do
    for size in 1024 2048 4096; do
        runBench "e1_shadow${size}_run${run}" --shadow-size "$size"
    done
done

for run in 1 2 3; do
    runBench "e2_cull_on_run${run}" --shadow-size 2048
    runBench "e2_cull_off_run${run}" --shadow-size 2048 --no-cull
done
