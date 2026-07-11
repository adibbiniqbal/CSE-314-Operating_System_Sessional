#!/usr/bin/bash

cd input_dir
declare -a filearr=$(ls -l)
cd analysis
filearr+=$(ls -l)
cd ..
cd footage
filearr+=$(ls -l)
cd ..
cd .. 

for line in "${filearr[@]}"; do
    IFS=" " read -r perm num owner user size month day time filename <<< "$line"
    if [[ "$perm" =~ ^[*x*]$ && "$filename" =~ ^[*.*]$ ]]; then
        mkdir -p /output_dir/"$month"
        cp /input_dir/"$filename" /output_dir/"$month"/"$filename"
        chmod -x /output_dir/"$month"/"$filename"
    fi
done

