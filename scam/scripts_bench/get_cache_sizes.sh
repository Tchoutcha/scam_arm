#!/usr/bin/bash

# This script retrieves and displays the sizes of various cache directories on a Linux system.

# It prints the following information:
# coherency_line_size  id  level  number_of_sets  physical_line_partition  shared_cpu_list  shared_cpu_map  size  type  uevent  ways_of_associativity
# Which are the cache attributes for each cache level in /sys/devices/system/cpu/cpuX/cache/indexY/

# Instead list all caches (L1 l2 l3 with ids) once
# Skip shared_cpu_list type
ATTRIBUTES=("id" "level" "size" "coherency_line_size" "number_of_sets" "physical_line_partition" "ways_of_associativity")

function list_all_cache_attributes {
    for cpu_dir in /sys/devices/system/cpu/cpu[0-9]*; do
        cpu=$(basename "$cpu_dir")
        for cache_dir in "$cpu_dir"/cache/index*; do
            # echo "Cache information for $cpu - $(basename "$cache_dir"):"
            for attribute in "${ATTRIBUTES[@]}"; do
                if [ -f "$cache_dir/$attribute" ]; then
                    value=$(cat "$cache_dir/$attribute")
                    echo -n "$value "
                fi
            done
            echo
        done
        # echo
    done
}

function parse_cache_info {
    local cache_info_line="$1"
    local extended="$2"
    
    IFS=' ' read -r id level size coherency_line_size number_of_sets physical_line_partition ways_of_associativity <<< "$cache_info_line"
    echo -n "Cache ID: $id"
    echo -n "Level: $level"
    echo -n "Size: $size"
    
    if [ "$extended" == "true" ]; then
        echo -n "Coherency Line Size: $coherency_line_size"
        echo -n "Number of Sets: $number_of_sets"
        echo -n "Physical Line Partition: $physical_line_partition"
        echo -n "Ways of Associativity: $ways_of_associativity"
    fi
    echo
}

extended_output=false
if [ "$1" == "--extended" ]; then
    extended_output=true
fi
# List all cache attributes once
IFS=$'\n'
for cache_info in $(list_all_cache_attributes | sort -u | uniq); do
    # echo $cache_info
    parse_cache_info $cache_info
    echo
done
IFS=$' \t\n'
