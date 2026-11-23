#!/usr/bin/bash

function expand_cpulist() {
    # Expand a CPU list string like "0-3,5,7-8" into "0,1,2,3,5,7,8"
    # get dash separated ranges and expand them
    local cpulist="$1"
    local expanded_list=""
    IFS=',' read -ra parts <<< "$cpulist"
    for part in "${parts[@]}"; do
        if [[ "$part" == *-* ]]; then
            IFS='-' read -r start end <<< "$part"
            for ((i=start; i<=end; i++)); do
                expanded_list+="$i,"
            done
        else
            expanded_list+="$part,"
        fi
    done
    # Remove trailing comma
    expanded_list="${expanded_list%,}"
    echo "$expanded_list"
}