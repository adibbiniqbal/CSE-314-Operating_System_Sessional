#!/bin/bash
(( count=0 ))


while IFS= read -r file; do
    while IFS= read -r line; do
        if [ "$line" == "#!/bin/bash" ]; then
            ((count++))
        fi
    done < "$file"
done < <(find . -type f)


# while IFS= read -r file; do
#     if grep -q "#!/bin/bash" "$file"; then
#         ((count++))
#     fi
# done < <(ls)


echo $count