#!/bin/bash

# Filepath: /home/cmounahh/cache_measure/bench_caches.sh

# Output CSV file
OUTPUT_FILE="cache_benchmark_results.csv"

# Number of iterations
ITERATIONS=100

# Ensure the benchmark binary exists
if [[ ! -x ./cache_bench ]]; then
    echo "Error: ./cache_bench not found or not executable."
    exit 1
fi

# Write CSV header
echo "Run,Test,L1-loads,L1-misses,LLC-loads,LLC-misses,Cycles,Accesses,Cycles/Access,Time/Access (ns)" > "$OUTPUT_FILE"

# Function to run a benchmark and parse results
run_benchmark() {
    local test_name=$1
    for ((i = 1; i <= ITERATIONS; i++)); do
        echo "Running $test_name benchmark (Run $i)..."
        output=$(./cache_bench "$test_name")

        # Parse the output
        l1_loads=$(echo "$output" | grep "L1-loads:" | awk '{print $2}')
        l1_misses=$(echo "$output" | grep "L1-misses:" | awk '{print $2}')
        llc_loads=$(echo "$output" | grep "LLC-loads:" | awk '{print $2}')
        llc_misses=$(echo "$output" | grep "LLC-misses:" | awk '{print $2}')
        cycles=$(echo "$output" | grep "Total cycles:" | awk '{print $3}')
        accesses=$(echo "$output" | grep "Total accesses:" | awk '{print $3}')
        cycles_per_access=$(echo "$output" | grep "Cycles/access:" | awk '{print $2}')
        time_per_access=$(echo "$output" | grep "Time/access:" | awk '{print $2}')

        # Append results to CSV
        echo "$i,$test_name,$l1_loads,$l1_misses,$llc_loads,$llc_misses,$cycles,$accesses,$cycles_per_access,$time_per_access" >> "$OUTPUT_FILE"

        sleep 0.1  # Brief pause between runs

    done
}

# Run benchmarks for l1, l2, and l3
run_benchmark "ram"
run_benchmark "l3"
run_benchmark "l2"
run_benchmark "l1"


echo "Benchmarking completed. Results saved to $OUTPUT_FILE."
