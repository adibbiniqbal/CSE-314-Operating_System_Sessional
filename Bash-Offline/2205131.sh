#!/usr/bin/bash

usage() {
    echo "BVCS - Bash Version Control System"
    echo "Usage: bvcs <subcommand> [arguments]"
    echo ""
    echo "Subcommands:"
    echo "  init               Initialize a new BVCS repository"
    echo "  add <file>...      Stage one or more files for the next commit"
    echo "  status             Show staged, modified, and untracked files"
    echo "  commit -m <msg>    Save a snapshot of all staged files"
    echo "  log                Display the full commit history"
    echo "  diff [file]        Compare working copy to the latest commit"
    echo "  restore <file>     Restore a file from the latest commit"
    echo "  help               Print usage information"
}

check_repo() {
    if [ ! -d ".bvcs" ]; then
        echo "Error: Not a BVCS repository. Run 'init' first."
        exit 1
    fi
}

init_repo() {
    if [ -d ".bvcs" ]; then
        echo "Error: BVCS repository already exists."
        exit 1
    fi
    mkdir -p .bvcs/objects
    touch .bvcs/staging
    touch .bvcs/log
    touch .bvcs/HEAD
    echo "Initialized empty BVCS repository."
}

add_files() {
    if [ $# -eq 0 ]; then
        echo "Error: No files specified."
        exit 1
    fi

    for file in "$@"; do
        if [ ! -e "$file" ] || [ -d "$file" ]; then
            echo "Error: '$file' not found."
            continue
        fi

        if grep -qx "$file" .bvcs/staging; then
            echo "Already staged: $file"
            continue
        fi

        echo "$file" >> .bvcs/staging
        echo "Staged: $file"
    done
}

show_status() {
    local head_commit
    head_commit=$(cat .bvcs/HEAD 2>/dev/null)
    local staged_count=0
    declare -A is_staged
    declare -a staged_list

    if [ -s .bvcs/staging ]; then
        while IFS= read -r file; do
            if [ -n "$file" ]; then
                staged_list+=("$file")
                is_staged["$file"]=1
                ((staged_count++))
            fi
        done < .bvcs/staging
    fi

    declare -A is_tracked
    local snap_dir=".bvcs/objects/$head_commit/files"
    if [ -n "$head_commit" ] && [ -d "$snap_dir" ]; then
        while IFS= read -r fullpath; do
            local relpath="${fullpath#$snap_dir/}"
            is_tracked["$relpath"]=1
        done < <(find "$snap_dir" -type f 2>/dev/null)
    fi

    local modified_count=0
    declare -a modified_list
    if [ -n "$head_commit" ]; then
        for file in "${!is_tracked[@]}"; do
            if [ -z "${is_staged["$file"]}" ]; then
                if [ ! -f "$file" ]; then
                    modified_list+=("$file")
                    ((modified_count++))
                elif ! diff -q "$snap_dir/$file" "$file" >/dev/null 2>&1; then
                    modified_list+=("$file")
                    ((modified_count++))
                fi
            fi
        done
    fi
    local OLD_IFS="$IFS"
    IFS=$'\n'
    sorted_modified=($(sort <<<"${modified_list[*]}"))

    local untracked_count=0
    declare -a untracked_list
    while IFS= read -r fullpath; do
        local file="${fullpath#./}"
        if [ -z "${is_staged["$file"]}" ] && [ -z "${is_tracked["$file"]}" ]; then
            untracked_list+=("$file")
            ((untracked_count++))
        fi
    done < <(find . -type f ! -path "./.bvcs/*" 2>/dev/null)
    IFS=$'\n'
    sorted_untracked=($(sort <<<"${untracked_list[*]}"))
    IFS="$OLD_IFS"

    if [ $staged_count -eq 0 ] && [ ${#sorted_modified[@]} -eq 0 ] && [ ${#sorted_untracked[@]} -eq 0 ]; then
        echo "Nothing to commit, working tree clean."
        return
    fi


    if [ $staged_count -gt 0 ]; then
        echo "Staged for commit:"
        for file in "${staged_list[@]}"; do
            echo "  $file"
        done
        echo ""
    fi

    if [ ${#sorted_modified[@]} -gt 0 ] && [ -n "$head_commit" ]; then
        echo "Modified (not staged):"
        for file in "${sorted_modified[@]}"; do
            echo "  $file"
        done
        echo ""
    fi

    if [ ${#sorted_untracked[@]} -gt 0 ]; then
        echo "Untracked files:"
        for file in "${sorted_untracked[@]}"; do
            echo "  $file"
        done
        echo ""
    fi
}

do_commit() {
    local msg=""

    while [ $# -gt 0 ]; do
        case "$1" in
            -m)
                if [ -n "$2" ]; then
                    msg="$2"
                    shift 2
                else
                    echo "Error: Commit message required. Use -m \"message\"."
                    exit 1
                fi ;;
            *)
                shift ;;
        esac
    done

    if [ -z "$msg" ]; then
        echo "Error: Commit message required. Use -m \"message\"."
        exit 1
    fi

    if [ ! -s .bvcs/staging ]; then
        echo "Error: Nothing to commit."
        exit 1
    fi

    local line_count
    line_count=$(wc -l < .bvcs/log)
    local next_id_num=$((line_count + 1))
    local commit_id
    commit_id=$(printf "%04d" "$next_id_num")
    local new_snap_dir=".bvcs/objects/$commit_id/files"
    mkdir -p "$new_snap_dir"
    local head_commit
    head_commit=$(cat .bvcs/HEAD 2>/dev/null)
    if [ -n "$head_commit" ] && [ -d  ".bvcs/objects/$head_commit/files" ]; then
        cp -r ".bvcs/objects/$head_commit/files/." "$new_snap_dir/" 2>/dev/null
    fi

    local files_committed=0
    while IFS= read -r file; do
        if [ -n "$file" ]; then
            local dest="$new_snap_dir/$file"
            mkdir -p "$(dirname "$dest")"
            cp "$file" "$dest"
            ((files_committed++))
        fi
    done < .bvcs/staging

    local timestamp
    timestamp=$(date +'%Y-%m-%d %H:%M:%S')
    echo "$msg" > ".bvcs/objects/$commit_id/message"
    echo "$timestamp" > ".bvcs/objects/$commit_id/timestamp"

    echo "$commit_id|$timestamp|$msg" >> .bvcs/log
    echo "$commit_id" > .bvcs/HEAD
    > .bvcs/staging
    echo "[$commit_id] $msg"
    echo "$files_committed file(s) committed."
}

show_log() {
    if [ ! -s .bvcs/log ]; then
        echo "No commits yet."
        return
    fi


    tac .bvcs/log | while IFS='|' read -r id ts msg; do
        if [ -n "$id" ]; then
            echo "commit $id"
            echo "Date:    $ts"
            echo "Message: $msg"
            echo ""
        fi
    done
}

show_diff() {
    local head_commit
    head_commit=$(cat .bvcs/HEAD 2>/dev/null)

    if [ -z "$head_commit" ]; then
        echo "Error: No commits yet."
        exit 1
    fi

    local snap_dir=".bvcs/objects/$head_commit/files"

    if [ $# -gt 0 ]; then
        local file="$1"
        if [ ! -f "$snap_dir/$file" ]; then
            echo "Error: '$file' is not tracked."
            exit 1
        fi

        if diff -q "$snap_dir/$file" "$file" >/dev/null 2>&1; then
            echo "$file: no changes."
        else
            diff -u --label "$snap_dir/$file" --label "$file" "$snap_dir/$file" "$file"
        fi
    else
        if [ ! -d "$snap_dir" ]; then
            return
        fi

        declare -a tracked_files
        while IFS= read -r fullpath; do
            tracked_files+=("${fullpath#$snap_dir/}")
        done < <(find "$snap_dir" -type f 2>/dev/null | sort)

        for file in "${tracked_files[@]}"; do
            if diff -q "$snap_dir/$file" "$file" >/dev/null 2>&1; then
                echo "$file: no changes."
            else
                diff -u --label "$snap_dir/$file" --label "$file" "$snap_dir/$file" "$file"
            fi
        done
    fi
}

restore_file() {
    if [ $# -eq 0 ]; then
        echo "Error: No file specified."
        exit 1
    fi

    local file="$1"
    local head_commit
    head_commit=$(cat .bvcs/HEAD 2>/dev/null)

    if [ -z "$head_commit" ]; then
        echo "Error: No commits yet."
        exit 1
    fi

    local snap_file=".bvcs/objects/$head_commit/files/$file"
    if [ ! -f "$snap_file" ]; then
        echo "Error: '$file' not found in commit $head_commit."
        exit 1
    fi

    echo -n "Restore '$file' from commit $head_commit? [y/N]: "
    read -r response

    if [[ "$response" =~ ^[yY]$ ]]; then
        mkdir -p "$(dirname "$file")"
        cp "$snap_file" "$file"
        echo "Restored: $file"
    else
        echo "Aborted."
        exit 0
    fi
}

if [ $# -eq 0 ]; then
    usage
    exit 0
fi

subcommand="$1"
shift

case "$subcommand" in
    init)
        init_repo
        ;;
    help)
        usage
        ;;
    add)
        check_repo
        add_files "$@"
        ;;
    status)
        check_repo
        show_status
        ;;
    commit)
        check_repo
        do_commit "$@"
        ;;
    log)
        check_repo
        show_log
        ;;
    diff)
        check_repo
        show_diff "$@"
        ;;
    restore)
        check_repo
        restore_file "$@"
        ;;
    *)
        echo "Error: Unknown subcommand '$subcommand'."
        exit 1
        ;;
esac