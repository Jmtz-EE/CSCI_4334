#!/bin/sh
# Runs the experiments for the second submission and writes one CSV row per run to
# results/results.csv. Plot the CSV with any tool (Python, R, a spreadsheet).
# The simulator is deterministic, so each configuration needs only one run.
#
# Add your own workload for experiment 4 by appending a "run" line at the end.

cd "$(dirname "$0")" || exit 2

if [ ! -x ./simulation_scheduler ]; then
    echo "simulation_scheduler not found; run make first"
    exit 2
fi

mkdir -p results
out=results/results.csv
echo "experiment,workload,algorithm,quantum,switch_cost,aging,att,awt,response,normalized_tat,utilization,context_switches,throughput,total_time" > "$out"

# run <experiment> <workload> <algorithm> <quantum> <switch_cost> [<aging>]
run() {
    experiment=$1 workload=$2 algorithm=$3 quantum=$4 switch_cost=$5 aging=${6:-}
    if [ "$algorithm" = rr ]; then
        quantum_arg="-quantum $quantum"
    else
        quantum_arg=""
        quantum=""
    fi
    if [ -n "$aging" ]; then
        aging_arg="-aging $aging"
    else
        aging_arg=""
    fi

    summary=$(./simulation_scheduler "-$algorithm" $quantum_arg $aging_arg -switch_cost "$switch_cost" -q "$workload") || {
        echo "failed: ./simulation_scheduler -$algorithm $quantum_arg $aging_arg -switch_cost $switch_cost $workload"
        exit 1
    }

    printf '%s\n' "$summary" | awk -F': *' -v prefix="$experiment,$workload,$algorithm,$quantum,$switch_cost,$aging" '
        /^Average turnaround/   { att = $2 }
        /^Average waiting/      { awt = $2 }
        /^Average response/     { response = $2 }
        /^Average normalized/   { normalized = $2 }
        /^CPU utilization/      { split($2, parts, "%"); utilization = parts[1] }
        /^Context switches/     { switches = $2 }
        /^Throughput/           { split($2, parts, " "); throughput = parts[1] }
        /^Total time/           { total = $2 }
        END { print prefix "," att "," awt "," response "," normalized "," utilization "," switches "," throughput "," total }
    ' >> "$out"
}

# Experiment 1: Round Robin quantum, with and without context-switch cost
for cost in 0 0.1 1; do
    for quantum in 1 2 5 10 20 50 100; do
        run quantum processes_float.txt rr "$quantum" "$cost"
    done
done

# Experiment 2: policy comparison on a CPU-bound and an I/O-heavy workload
for workload in processes_float.txt processes_io.txt; do
    for cost in 0 0.1; do
        for algorithm in fifo rr spn srtf; do
            run policies "$workload" "$algorithm" 10 "$cost"
        done
    done
done

# Experiment 3: context-switch cost
for cost in 0 0.05 0.1 0.25 0.5 1; do
    run switch_cost processes_float.txt rr 2 "$cost"
    run switch_cost processes_float.txt rr 10 "$cost"
    run switch_cost processes_float.txt srtf 0 "$cost"
done

# Experiment 4: your own workload, for example
# run my_workload my_workload.txt fifo 0 0

# Experiment 5 (extra credit): aging. Uncomment once Task 7 passes make test-extra.
# for aging in 0 1 2 5 10; do
#     run aging processes_priority.txt priority 0 0 "$aging"
# done

echo "wrote $(($(wc -l < "$out") - 1)) runs to $out"