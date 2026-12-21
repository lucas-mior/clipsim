# shellcheck shell=sh

# shellcheck disable=SC2086

set -e

find . -iname "*temp_delete_me*" -delete

case ${RED:-} in
''|'\033[01;38;2;255;000;000'|'\033[01;38;2;255;000;000m')
    RED=$(printf '\033[01;38;2;255;000;000m')
    ;;
esac

case ${RES:-} in
''|'\033[0;m'|'\033[0m')
    RES=$(printf '\033[0m')
    ;;
esac

export RED RES

error () {
    >&2 printf "$@"
    return
}

# shellcheck source=./cbase/functions_forbidden.sh
. ./cbase/functions_forbidden.sh

common_command_exists () {
    command -v "$1" > /dev/null 2>&1
}

if [ -n "$BASH_VERSION" ]; then
    # shellcheck disable=SC3044
    shopt -s expand_aliases
fi

alias trace_on='set -x'
# alias trace_off='set -x'
alias trace_off='{ set +x; } 2>/dev/null'

common_get_compiler() {
    case "$1" in
    debug|test)
        CC="${CC:-tcc}"
        ;;
    fast_feedback)
        CC="${CC:-clang}"
        ;;
    cross)
        CC="zig cc"
        ;;
    meta)
        CC="${CC_META:-tcc}"
        ;;
    *)
        CC="${CC:-cc}"
        ;;
    esac

    executable=$(echo "$CC" | awk '{print $1}')
    if ! command -v "$executable" > /dev/null 2>&1; then
        CC=cc
    fi

    if [ "$CC" = "cc" ]; then
        CC=$(basename "$(realpath "$(command -v cc)")")
        
        if [ "$CC" = "cc" ]; then
            if cc --version 2>&1 | grep -qi "clang"; then
                CC="clang"
            elif cc --version 2>&1 | grep -qi "gcc"; then
                CC="gcc"
            fi
        fi
    fi

    echo "$CC"
}

common_compiler_cache_key() {
    cache_compiler=${1:-cc}
    cache_compiler_key=${cache_compiler##*/}

    printf '%s\n' "$cache_compiler_key" | sed 's/[^A-Za-z0-9_.-]/_/g'
    return
}

common_get_program() {
    if [ -z "$1" ]; then
        error "common_get_program <full_path_to_build.sh>"
        exit 1
    fi
    basename "$(readlink -f "$(dirname "$1")")"
}

cross_targets=
if common_command_exists zig; then
    cross_targets=$(zig targets \
                    | sed -n '/\.libc = \.{/,/},/ s/^[[:space:]]*"\(.*\)".*/\1/p' \
                    | sort \
                    | grep -v "32" \
                    | grep -v -- "^arc-" \
                    | grep -v -- "^armeb-" \
                    | grep -v -- "^m68k-" \
                    | grep -v -- "^loongarch64-linux-gnusf" \
                    | grep -v -- "^sparc-" \
                    | grep -v -- "^sparc64-" \
                    | grep -v -- "^csky-")
fi
echo "cross_targets = $cross_targets" > /dev/null

common_outdated () {
    rebuild_target=$1
    shift

    if [ ! -e "$rebuild_target" ]; then
        return 0
    fi

    for source_file do
        if [ -e "$source_file" ] \
                && [ "$source_file" -nt "$rebuild_target" ]; then
            return 0
        fi
    done

    outdated_sources=$(awk -f cbase/common_outdated.awk "$@")
    while IFS= read -r source_file; do
        if [ -n "$source_file" ] \
                && [ "$source_file" -nt "$rebuild_target" ]; then
            return 0
        fi
    done <<EOF_OUTDATED
$outdated_sources
EOF_OUTDATED

    if [ -d cbase ] \
            && find cbase -type f -newer "$rebuild_target" | grep -q .; then
        return 0
    fi

    return 1
}

common_target_supported () {
    target_list=$1
    wanted=$2

    printf '%s\n' "$target_list" | awk -v wanted="$wanted" '
        {
            line = $0
            sub(/^# /, "", line)
        }
        line == wanted { found = 1 }
        END { exit !found }
    '
}


common_build_parse_args () {
    mode=${1:-debug}
    target=${2:-}

    if [ "${1:-}" = "tags" ]; then
        mode=tags
        target=${2:-}
    elif [ -n "${1:-}" ] && [ -f "$1" ]; then
        mode=debug
        target=$1
    fi

    target_line=$mode
    if [ "$mode" = "cross" ] && [ -n "$target" ]; then
        target_line="$mode $target"
    fi

    return 0
}

common_build_validate_mode () {
    build_script=$1
    build_targets=$2

    if ! common_target_supported "$build_targets" "$target_line" \
            && ! common_target_supported "$build_targets" "$mode"; then
        echo "usage: $build_script <mode> [target]"
        printf '%s\n' "$build_targets"
        exit 1
    fi

    return 0
}

common_build_print_invocation () {
    project=$1

    if [ -n "${target:-}" ]; then
        printf '\n%s %s%s %s%s\n' \
            "$project" "$RED" "$mode" "$target" "$RES"
    else
        printf '\n%s %s%s%s\n' "$project" "$RED" "$mode" "$RES"
    fi

    return 0
}


common_build_unknown_mode () {
    if [ ! -f "${mode:-}" ]; then
        echo "Unknown mode $mode"
        exit 1
    fi

    return 0
}

common_build_cross_all () {
    cross_grep_out=${1:-}

    if [ "${target:-}" != "all" ]; then
        return 0
    fi

    cross_all_targets=$cross_targets
    if [ -n "$cross_grep_out" ]; then
        cross_all_targets=$(
            printf '%s\n' "$cross_targets" \
                | grep -v -- "$cross_grep_out" \
                || true
        )
    fi

    ncross=$(printf '%s\n' "$cross_all_targets" | wc -l)
    i=1

    for cross_target in $cross_all_targets; do
        echo "$i / $ncross"
        i=$((i+1))
        if ! "$0" cross "$cross_target" 2>&1 | head -n 200; then
            exit 1
        fi
    done

    exit 0
}

common_build_test_all () {
    if [ "$#" -lt 2 ]; then
        error "common_build_test_all <targets> <compiler> [compiler...]\n"
        exit 1
    fi

    test_all_targets=$1
    shift

    for build_target in $test_all_targets; do
        echo "target=$build_target"

        for compiler do
            printf '\nCC=%s%s%s\n' "$RED" "$compiler" "$RES"
            CC="$compiler" "$0" "$build_target" || exit 3
        done
    done

    for cross_target in $cross_targets; do
        echo "target=cross $cross_target"
        "$0" cross "$cross_target" || exit 3
    done

    exit 0
}

common_build_run_analyzers () {
    analyzer_mode=${1:-debug}
    analyzer_gcc_cflags=${2:-}

    if [ -z "$analyzer_gcc_cflags" ]; then
        analyzer_gcc_cflags="-fanalyzer -fdiagnostics-color=never"
    fi

    set +e

    # CC=gcc CFLAGS="$analyzer_gcc_cflags" "$0" "$analyzer_mode"

    analyzer_clang_cflags="--analyze -Xanalyzer -analyzer-output=text"
    analyzer_clang_cflags="$analyzer_clang_cflags -Xanalyzer -analyzer-werror"
    analyzer_clang_cflags="$analyzer_clang_cflags -Xanalyzer"
    analyzer_clang_cflags="$analyzer_clang_cflags -analyzer-opt-analyze-headers"
    analyzer_clang_cflags="$analyzer_clang_cflags -Wno-unused-command-line-argument"
    analyzer_clang_cflags="$analyzer_clang_cflags -fno-color-diagnostics"
    CC=clang CFLAGS="$analyzer_clang_cflags" "$0" "$analyzer_mode"

    exit 0
}

# GCC/Clang dependency files list the headers included by one object.
# Return success when any prerequisite changed or the depfile is missing.
common_build_depfile_outdated () {
    dep_object=$1
    dep_file="$dep_object.d"

    if [ ! -f "$dep_object" ] || [ ! -f "$dep_file" ]; then
        return 0
    fi

    dep_paths=$(awk '
        NR == 1 {sub(/^[^:]*:/, "")}
        {
            continued = ($0 ~ /\\$/)
            sub(/\\$/, "")
            printf " %s", $0
            if (!continued) {exit}
        }
    ' "$dep_file")
    for dep_path in $dep_paths; do
        if [ ! -f "$dep_path" ] || [ "$dep_path" -nt "$dep_object" ]; then
            return 0
        fi
    done
    return 1
}

# Compile one executable's entry point incrementally and link cached archives.
# Link each time: bin/<name> is shared with unity builds and other compilers.
common_build_incremental_archive_binary () {
    if [ "$#" -ne 5 ]; then
        error "common_build_incremental_archive_binary "
        error "<exe> <source> <compile_flags> <objects> <link_flags>\n"
        exit 1
    fi

    incremental_archive_exe=$1
    incremental_archive_source=$2
    incremental_archive_compile_flags=$3
    incremental_archive_objects=$4
    incremental_archive_link_flags=$5
    incremental_archive_compiler_key=$(common_compiler_cache_key "$CC")
    incremental_archive_objdir="bin/obj/${mode:-debug}"
    incremental_archive_objdir="$incremental_archive_objdir/$incremental_archive_compiler_key/targets"
    incremental_archive_object="$incremental_archive_objdir/${incremental_archive_source%.c}.o"
    incremental_archive_flags_file="$incremental_archive_object.flags"
    incremental_archive_flags="CC=$CC
COMPILE_FLAGS=$incremental_archive_compile_flags"

    mkdir -p "$(dirname "$incremental_archive_object")"
    incremental_archive_rebuild=0
    if [ ! -f "$incremental_archive_flags_file" ] \
            || ! printf '%s\n' "$incremental_archive_flags" \
                | cmp -s - "$incremental_archive_flags_file"; then
        incremental_archive_rebuild=1
    elif [ ! -f "$incremental_archive_object" ]; then
        incremental_archive_rebuild=1
    else
        case "$CC" in
        *tcc*)
            if [ "$incremental_archive_source" -nt "$incremental_archive_object" ] \
                    || find src cbase cmeta -type f -name '*.h' \
                        -newer "$incremental_archive_object" \
                        -print | grep -q .; then
                incremental_archive_rebuild=1
            fi
            ;;
        *)
            if common_build_depfile_outdated "$incremental_archive_object"; then
                incremental_archive_rebuild=1
            fi
            ;;
        esac
    fi

    if [ "$incremental_archive_rebuild" -eq 1 ]; then
        incremental_archive_depflags=
        case "$CC" in
        *tcc*) ;;
        *)
            incremental_archive_depflags="-MMD -MP"
            incremental_archive_depflags="$incremental_archive_depflags -MF $incremental_archive_object.d"
            ;;
        esac
        trace_on
        $CC $incremental_archive_compile_flags \
            $incremental_archive_depflags \
            -c "$incremental_archive_source" \
            -o "$incremental_archive_object"
        trace_off
        printf '%s\n' "$incremental_archive_flags" \
            > "$incremental_archive_flags_file"
    fi

    trace_on
    $CC $incremental_archive_compile_flags \
        -o "$incremental_archive_exe" "$incremental_archive_object" \
        $incremental_archive_objects $incremental_archive_link_flags
    trace_off
    return 0
}

common_build_incremental_roots_are_newer () {
    incremental_rebuild_target=$1
    incremental_rebuild_roots=${COMMON_BUILD_INCREMENTAL_ROOTS:-cbase}

    for incremental_rebuild_root in $incremental_rebuild_roots; do
        if [ -d "$incremental_rebuild_root" ] \
                && find "$incremental_rebuild_root" -type f \
                    -newer "$incremental_rebuild_target" \
                    -print | grep -q .; then
            return 0
        fi
    done

    return 1
}

common_build_incremental_binary () {
    if [ "$#" -ne 5 ]; then
        error "common_build_incremental_binary <exe> <source_root> "
        error "<main_source> <compile_flags> <link_flags>\n"
        exit 1
    fi

    incremental_exe=$1
    incremental_source_root=$2
    incremental_main_source=$3
    incremental_compile_flags=$4
    incremental_link_flags=$5

    incremental_mode=${mode:-debug}
    incremental_compiler_key=$(common_compiler_cache_key "$CC")
    if [ "${COMMON_BUILD_INCREMENTAL_OBJDIR+set}" = set ]; then
        incremental_objdir=$COMMON_BUILD_INCREMENTAL_OBJDIR
    else
        incremental_objdir="bin/obj/$incremental_mode/$incremental_compiler_key"
    fi
    incremental_main_obj="$incremental_objdir/${incremental_main_source%.c}.o"
    incremental_flags_file=$incremental_objdir/flags
    incremental_source_files=
    incremental_source_objects=

    for incremental_source_file in "$incremental_source_root"/*.c; do
        if [ ! -f "$incremental_source_file" ]; then
            continue
        fi
        if [ "$incremental_source_file" = "$incremental_main_source" ]; then
            continue
        fi

        incremental_source_obj=${incremental_source_file%.c}.o
        incremental_source_obj=$incremental_objdir/$incremental_source_obj
        incremental_source_files="$incremental_source_files "
        incremental_source_files="$incremental_source_files$incremental_source_file"
        incremental_source_objects="$incremental_source_objects "
        incremental_source_objects="$incremental_source_objects$incremental_source_obj"
    done

    for incremental_source_dir in "$incremental_source_root"/*; do
        if [ ! -d "$incremental_source_dir" ]; then
            continue
        fi

        incremental_source_subdir=${incremental_source_dir#$incremental_source_root/}

        for incremental_source_file in "$incremental_source_dir"/*.c; do
            if [ ! -f "$incremental_source_file" ]; then
                continue
            fi

            if awk -v source_subdir="$incremental_source_subdir" '
                /^[[:space:]]*#[[:space:]]*include[[:space:]]*"/ {
                    include = $0
                    sub(/^[^"]*"/, "", include)
                    sub(/".*$/, "", include)

                    pattern = "^" source_subdir "/.*\\.c$"
                    if (include ~ pattern) {
                        found = 1
                    }
                }
                END { exit !found }
            ' "$incremental_source_file"; then
                continue
            fi

            incremental_source_obj=${incremental_source_file%.c}.o
            incremental_source_obj=$incremental_objdir/$incremental_source_obj
            incremental_source_files="$incremental_source_files "
            incremental_source_files="$incremental_source_files$incremental_source_file"
            incremental_source_objects="$incremental_source_objects "
            incremental_source_objects="$incremental_source_objects$incremental_source_obj"
        done
    done

    if [ -z "$incremental_source_files" ]; then
        error "no incremental source files found under %s subfolders\n" \
            "$incremental_source_root"
        exit 1
    fi

    mkdir -p "$(dirname "$incremental_main_obj")"

    for incremental_source_object in $incremental_source_objects; do
        mkdir -p "$(dirname "$incremental_source_object")"
    done

    incremental_debug_flags="CC=$CC
SOURCE_ROOT=$incremental_source_root
MAIN_SOURCE=$incremental_main_source
COMPILE_FLAGS=$incremental_compile_flags
COMMON_ROOTS=${COMMON_BUILD_INCREMENTAL_ROOTS:-cbase}
SOURCE_FILES=$incremental_source_files"
    if [ ! -f "$incremental_flags_file" ] \
            || ! printf '%s\n' "$incremental_debug_flags" \
                | cmp -s - "$incremental_flags_file"; then
        rm -f "$incremental_main_obj"
        for incremental_source_object in $incremental_source_objects; do
            rm -f "$incremental_source_object"
        done

        printf '%s\n' "$incremental_debug_flags" > "$incremental_flags_file"
    fi

    incremental_compile_pids=

    for incremental_source_file in $incremental_source_files; do
        incremental_source_object=${incremental_source_file%.c}.o
        incremental_source_object=$incremental_objdir/$incremental_source_object
        incremental_source_dir=$(dirname "$incremental_source_file")

        if [ ! -f "$incremental_source_object" ] \
                || [ "$incremental_source_file" -nt "$incremental_source_object" ] \
                || find "$incremental_source_dir" -maxdepth 1 -type f \
                    -name '*.h' \
                    -newer "$incremental_source_object" -print | grep -q . \
                || find "$incremental_source_root" -mindepth 2 \
                    -maxdepth 2 -type f \
                    -name '*.h' \
                    -newer "$incremental_source_object" -print | grep -q . \
                || find "$incremental_source_root" -maxdepth 1 \
                    -type f -name '*.h' \
                    -newer "$incremental_source_object" -print | grep -q . \
                || common_build_incremental_roots_are_newer \
                    "$incremental_source_object"; then
            (
                trace_on
                $CC \
                    $incremental_compile_flags \
                    -c "$incremental_source_file" \
                    -o "$incremental_source_object"
                trace_off
            ) &
            incremental_compile_pids="$incremental_compile_pids $!"
        fi
    done

    if [ ! -f "$incremental_main_obj" ] \
            || [ "$incremental_main_source" -nt "$incremental_main_obj" ] \
            || find "$incremental_source_root" -maxdepth 1 \
                -type f -name '*.h' \
                -newer "$incremental_main_obj" -print | grep -q . \
            || find "$incremental_source_root" -mindepth 2 -maxdepth 2 \
                -type f -name '*.h' \
                -newer "$incremental_main_obj" -print | grep -q . \
            || common_build_incremental_roots_are_newer \
                "$incremental_main_obj"; then
        (
            trace_on
            $CC \
                $incremental_compile_flags \
                -DPROJECT_INCREMENTAL_BUILD=1 \
                -c "$incremental_main_source" \
                -o "$incremental_main_obj"
            trace_off
        ) &
        incremental_compile_pids="$incremental_compile_pids $!"
    fi

    incremental_compile_failed=0
    for incremental_compile_pid in $incremental_compile_pids; do
        if ! wait "$incremental_compile_pid"; then
            incremental_compile_failed=1
        fi
    done
    if [ "$incremental_compile_failed" != 0 ]; then
        exit 1
    fi

    trace_on
    $CC \
        -o "$incremental_exe" \
        "$incremental_main_obj" \
        $incremental_source_objects \
        $incremental_link_flags
    trace_off

    return 0
}

common_option_remove() {
    remove=$2
    result=""

    for option in $1; do
        if [ "$option" = "$remove" ]; then
            continue
        fi

        if [ -z "$result" ]; then
            result=$option
        else
            result="$result $option"
        fi
    done

    printf '%s\n' "$result"
}

common_msvc_add_utf8_cflags() {
    result="$*"

    for flag do
        case "$flag" in
        /utf-8)
            printf '%s\n' "$result"
            return
            ;;
        esac
    done

    if [ -z "$result" ]; then
        printf '%s\n' "/utf-8"
    else
        printf '%s\n' "$result /utf-8"
    fi

    return
}

common_gcc_flags_to_msvc() {
    compiler=clang-cl
    result=""
    next_is_linker_flag=0

    case "${1:-}" in
    clang-cl|cl)
        compiler=$1
        shift
        ;;
    esac

    for flag do
        if [ "$next_is_linker_flag" -eq 1 ]; then
            next_is_linker_flag=0
        else
            case "$flag" in
            -I*)
                path=${flag#-I}
                if common_command_exists cygpath; then
                    path=$(cygpath -m "$path" 2>/dev/null || printf '%s\n' "$path")
                fi
                case "$compiler" in
                clang-cl)
                    flag="/clang:-I$path"
                    ;;
                cl)
                    flag="/I$path"
                    ;;
                esac
                ;;
            -D*)
                flag="/D${flag#-D}"
                ;;
            -U*)
                flag="/U${flag#-U}"
                ;;
            -std=*)
                flag="/std:${flag#-std=}"
                ;;
            -g|-g[0-9]*)
                flag="/Z7"
                ;;
            -O0)
                case "$compiler" in
                clang-cl) flag="/clang:-O0" ;;
                cl) flag="/Od" ;;
                esac
                ;;
            -Og)
                case "$compiler" in
                clang-cl) flag="/clang:-Og" ;;
                cl) flag="/Od" ;;
                esac
                ;;
            -O1)
                case "$compiler" in
                clang-cl) flag="/clang:-O1" ;;
                cl) flag="/O1" ;;
                esac
                ;;
            -O2|-O3|-Ofast)
                case "$compiler" in
                clang-cl) flag="/clang:-O2" ;;
                cl) flag="/O2" ;;
                esac
                ;;
            -Os|-Oz)
                case "$compiler" in
                clang-cl) flag="/clang:$flag" ;;
                cl) flag="/O1" ;;
                esac
                ;;
            -Wa,*|-Wl,*|-Wp,*)
                case "$compiler" in
                clang-cl) flag="/clang:$flag" ;;
                cl) continue ;;
                esac
                ;;
            -W*)
                continue
                ;;
            -fsanitize=undefined)
                continue
                ;;
            -fuse-ld=*)
                case "$compiler" in
                clang-cl) flag="/clang:$flag" ;;
                cl) continue ;;
                esac
                ;;
            -flto|-march=*|-ftree-vectorize)
                case "$compiler" in
                clang-cl) flag="/clang:$flag" ;;
                cl) continue ;;
                esac
                ;;
            -lm|-lpthread|-pthread)
                case "$compiler" in
                clang-cl)
                    case "$CLANG_CL_TARGET" in
                    *linux*|*darwin*|*bsd*)
                        flag="-Xlinker $flag"
                        ;;
                    *)
                        continue
                        ;;
                    esac
                    ;;
                cl)
                    continue
                    ;;
                esac
                ;;
            -Xlinker)
                next_is_linker_flag=1
                ;;
            esac
        fi

        if [ -z "$result" ]; then
            result=$flag
        else
            result="$result $flag"
        fi
    done

    printf '%s\n' "$result"
}


common_test_cbase_archive_sources () {
    awk '
        /^#define CBASE_IMPLEMENTED 1$/ {
            implementation = 1
            next
        }
        implementation \
                && /^[[:space:]]*#[[:space:]]*include[[:space:]]*"[^"]+\.c"/ {
            source = $0
            sub(/^[^"]*"/, "", source)
            sub(/".*$/, "", source)
            print "cbase/" source
        }
    ' cbase/cbase.h
}

common_test_cbase_source_is_include_only () {
    source_file=$1
    include_only_pattern='^[[:space:]]*#[[:space:]]*define[[:space:]]+'
    include_only_pattern="${include_only_pattern}CBASE_INCLUDE_ONLY"
    include_only_pattern="${include_only_pattern}[[:space:]]+1([[:space:]]|$)"

    grep -Eq "$include_only_pattern" "$source_file"
}

common_test_prepare_cbase_archive () {
    test_cbase_archive=

    if [ "${TEST_CBASE_ARCHIVE:-1}" = 0 ]; then
        return 0
    fi

    case "${mode:-}" in
    cross)
        return 0
        ;;
    esac

    case "$CC" in
    clang-cl|*/clang-cl|cl|*/cl|cl.exe|*/cl.exe)
        return 0
        ;;
    esac

    test_cbase_ar=${AR:-ar}
    test_cbase_ar_program=$(printf '%s\n' "$test_cbase_ar" | awk '{print $1}')
    if ! common_command_exists "$test_cbase_ar_program"; then
        error "Static archive tool not found: %s\n" "$test_cbase_ar_program"
        exit 1
    fi

    test_cbase_compiler_key=$(common_compiler_cache_key "$CC")
    if [ "${TEST_CBASE_OBJDIR+set}" = set ]; then
        test_cbase_objdir=$TEST_CBASE_OBJDIR
    else
        test_cbase_objdir="bin/obj/test-cbase/$test_cbase_compiler_key"
    fi
    test_cbase_archive=$test_cbase_objdir/libcbase.a
    test_cbase_flags_file=$test_cbase_objdir/flags
    test_cbase_compile_flags="$CPPFLAGS $TEST_CPPFLAGS $CFLAGS $TEST_CFLAGS"
    if [ "${TEST_DEFINE_TESTING:-1}" != 0 ]; then
        test_cbase_compile_flags="$test_cbase_compile_flags -DTESTING=1"
    fi

    test_cbase_compile_flags="$test_cbase_compile_flags $TEST_EXTRA_DEFS"

    test_cbase_sources=
    test_cbase_objects=
    for test_cbase_source in $(common_test_cbase_archive_sources); do
        if [ ! -f "$test_cbase_source" ]; then
            error "Cbase archive source not found: %s\n" "$test_cbase_source"
            exit 1
        fi
        if common_test_cbase_source_is_include_only "$test_cbase_source"; then
            continue
        fi

        test_cbase_module=${test_cbase_source##*/}
        test_cbase_module=${test_cbase_module%.c}
        test_cbase_object=$test_cbase_objdir/$test_cbase_module.o
        test_cbase_sources="$test_cbase_sources $test_cbase_source"
        test_cbase_objects="$test_cbase_objects $test_cbase_object"
    done

    if [ -z "$test_cbase_sources" ]; then
        error "No cbase archive sources found.\n"
        exit 1
    fi

    mkdir -p "$test_cbase_objdir"

    test_cbase_flags="CC=$CC
AR=$test_cbase_ar
OS=${OS:-}
COMPILE_FLAGS=$test_cbase_compile_flags
SOURCES=$test_cbase_sources"
    if [ ! -f "$test_cbase_flags_file" ] \
            || ! printf '%s\n' "$test_cbase_flags" \
                | cmp -s - "$test_cbase_flags_file"; then
        rm -f "$test_cbase_objdir"/*.o "$test_cbase_archive"
        printf '%s\n' "$test_cbase_flags" > "$test_cbase_flags_file"
    fi

    test_cbase_rebuild_all=0
    if [ ! -f "$test_cbase_archive" ] \
            || [ cbase/common.sh -nt "$test_cbase_archive" ] \
            || find cbase -type f \
                \( -name '*.c' -o -name '*.h' \) \
                -newer "$test_cbase_archive" -print | grep -q .; then
        test_cbase_rebuild_all=1
    fi

    test_cbase_compile_pids=
    test_cbase_rebuild_archive=$test_cbase_rebuild_all
    for test_cbase_source in $test_cbase_sources; do
        test_cbase_module=${test_cbase_source##*/}
        test_cbase_module=${test_cbase_module%.c}
        test_cbase_object=$test_cbase_objdir/$test_cbase_module.o

        if [ "$test_cbase_rebuild_all" != 0 ] \
                || [ ! -f "$test_cbase_object" ]; then
            test_cbase_rebuild_archive=1
            (
                trace_on
                $CC \
                    $test_cbase_compile_flags \
                    -DTESTING_$test_cbase_module=0 \
                    -c "$test_cbase_source" \
                    -o "$test_cbase_object"
                trace_off
            ) &
            test_cbase_compile_pids="$test_cbase_compile_pids $!"
        elif [ "$test_cbase_object" -nt "$test_cbase_archive" ]; then
            test_cbase_rebuild_archive=1
        fi
    done

    test_cbase_compile_failed=0
    for test_cbase_compile_pid in $test_cbase_compile_pids; do
        if ! wait "$test_cbase_compile_pid"; then
            test_cbase_compile_failed=1
        fi
    done
    if [ "$test_cbase_compile_failed" != 0 ]; then
        exit 1
    fi

    for test_cbase_object in $test_cbase_objects; do
        if [ ! -f "$test_cbase_object" ]; then
            error "Cbase archive object not found: %s\n" "$test_cbase_object"
            exit 1
        fi
    done

    if [ "$test_cbase_rebuild_archive" != 0 ]; then
        rm -f "$test_cbase_archive"
        trace_on
        $test_cbase_ar rcs "$test_cbase_archive" $test_cbase_objects
        trace_off
    fi

    return 0
}

common_test_run_binary () {
    test_exe=$1
    test_status=0

    if [ -n "${TEST_STDIN:-}" ]; then
        "$test_exe" < "$TEST_STDIN" || test_status=$?
    else
        "$test_exe" < /dev/null || test_status=$?
    fi

    if [ "$test_status" != 0 ]; then
        error "Test executable failed: %s\n" "$test_exe"
        error "Exit status: %s\n" "$test_status"
    fi

    return "$test_status"
}

common_test_debugger () {
    test_exe=$1

    if common_command_exists gdb; then
        gdb --quiet \
            -ex run -ex backtrace -ex quit \
            "$test_exe" < /dev/null 2>&1 || true
    elif common_command_exists lldb; then
        lldb \
            --batch \
            --one-line "run" \
            --one-line "bt" \
            -- "$test_exe" < /dev/null 2>&1 || true
    fi

    return 0
}

common_test_source_is_excluded () {
    test_src=$1
    test_name=$(basename "$test_src")
    test_module=${test_name%.c}
    test_exclude_pattern="(^|/)(stc|bin/obj)/"

    if [ "${TEST_SKIP_MAIN:-1}" != 0 ] \
            && echo "$test_name" | grep -Eq '^main[^/]*\.c$'; then
        return 0
    fi

    if [ -n "${TEST_EXCLUDE_PATTERN:-}" ]; then
        test_exclude_pattern="$test_exclude_pattern|$TEST_EXCLUDE_PATTERN"
    fi

    if echo "$test_src" | grep -Eq "$test_exclude_pattern"; then
        return 0
    fi

    if [ -z "${TEST_FILTER:-}" ] \
            && [ -n "${TEST_EXCLUDE_UNFILTERED_PATTERN:-}" ] \
            && echo "$test_src" \
                | grep -Eq "$TEST_EXCLUDE_UNFILTERED_PATTERN"; then
        return 0
    fi

    if [ "${TEST_REQUIRE_TESTING_MARKER:-1}" != 0 ] \
            && ! grep -q "TESTING_$test_module" "$test_src"; then
        return 0
    fi

    return 1
}

common_test_executable_path () {
    test_module=$1

    if [ -n "${TEST_EXE_PATH:-}" ]; then
        printf '%s\n' "$TEST_EXE_PATH"
        return 0
    fi

    if [ "${TEST_EXE_SUFFIX+set}" = set ]; then
        test_exe_suffix=$TEST_EXE_SUFFIX
    else
        case "${CC:-}" in
        clang-cl|*/clang-cl)
            test_exe_suffix=_test.exe
            ;;
        cl|*/cl|cl.exe|*/cl.exe)
            test_exe_suffix=_test.exe
            ;;
        *)
            test_exe_suffix=_test
            ;;
        esac
    fi

    if [ "${TEST_TMPDIR+set}" = set ]; then
        test_tmpdir=$TEST_TMPDIR
    else
        case "${CC:-}" in
        clang-cl|*/clang-cl|cl|*/cl|cl.exe|*/cl.exe)
            case "$(uname -a)" in
            *MINGW*|*MSYS*|*CYGWIN*)
                test_tmpdir=.test-tmp
                ;;
            *)
                test_tmpdir=${TMPDIR:-/tmp}
                ;;
            esac
            ;;
        *)
            test_tmpdir=${TMPDIR:-/tmp}
            ;;
        esac
    fi

    printf '%s/%s%s\n' \
        "$test_tmpdir" \
        "$test_module" \
        "$test_exe_suffix"
}

common_test_compile_and_run_source () {
    test_src=$1
    test_name=$(basename "$test_src")
    test_module=${test_name%.c}
    test_exe=$(common_test_executable_path "$test_module")
    test_cc=$CC
    test_cmd_flags="$CPPFLAGS $TEST_CPPFLAGS $CFLAGS $TEST_CFLAGS"
    test_added_flags=""
    test_tail_ldflags="$LDFLAGS"
    test_run_after_compile=1
    test_msvc_compiler=
    test_use_cbase_archive=0

    mkdir -p "$(dirname "$test_exe")"

    printf "\nTesting ${RED}%s${RES} ...\n" "$test_src"

    if [ -n "${TEST_WINDOWS_SOURCE_PATTERN:-}" ] \
            && echo "$test_src" | grep -Eq "$TEST_WINDOWS_SOURCE_PATTERN"; then
        if ! common_command_exists zig; then
            return 0
        fi

        test_cc="zig cc"
        test_windows_target=x86_64-windows-gnu
        test_windows_flags=$(common_option_remove \
            "$test_cmd_flags" "-D_GNU_SOURCE")
        test_cmdline="$test_cc $test_windows_flags -target $test_windows_target"
        test_tail_ldflags=${TEST_WINDOWS_LDFLAGS:-}
        test_run_after_compile=${TEST_WINDOWS_RUN:-1}
    else
        if [ -n "${test_cbase_archive:-}" ]; then
            test_use_cbase_archive=1
        fi

        case "$test_cc" in
        clang-cl|*/clang-cl)
            test_msvc_compiler=clang-cl
            if [ -z "$CLANG_CL_TARGET" ]; then
                case "$(uname -a)" in
                *Linux*|*Darwin*|*BSD*)
                    CLANG_CL_TARGET=$(cc -dumpmachine 2>/dev/null || true)
                    ;;
                esac
            fi
            if [ -n "$CLANG_CL_TARGET" ]; then
                test_cmd_flags="$test_cmd_flags --target=$CLANG_CL_TARGET"
            fi
            test_cmd_flags=$(common_gcc_flags_to_msvc \
                "$test_msvc_compiler" $test_cmd_flags)
            test_cmd_flags=$(common_msvc_add_utf8_cflags $test_cmd_flags)
            ;;
        cl|*/cl|cl.exe|*/cl.exe)
            test_msvc_compiler=cl
            test_cmd_flags=$(common_gcc_flags_to_msvc \
                "$test_msvc_compiler" $test_cmd_flags)
            test_cmd_flags=$(common_msvc_add_utf8_cflags $test_cmd_flags)
            ;;
        esac
        if [ -n "$test_msvc_compiler" ]; then
            test_cmd_flags="$test_cmd_flags /nologo"
        fi
        test_cmdline="$test_cc $test_cmd_flags"
    fi

    if [ "${TEST_DEFINE_MODULE:-1}" != 0 ]; then
        test_added_flags="$test_added_flags -DTESTING_$test_module=1"
    fi

    if [ "${TEST_DEFINE_TESTING:-1}" != 0 ]; then
        test_added_flags="$test_added_flags -DTESTING=1"
    fi

    if [ "$test_use_cbase_archive" != 0 ]; then
        test_added_flags="$test_added_flags -DCBASE_SEPARATE_COMPILATION=1"
    fi

    test_added_flags="$test_added_flags $TEST_EXTRA_DEFS"
    if [ -n "$test_msvc_compiler" ]; then
        test_added_flags=$(common_gcc_flags_to_msvc \
            "$test_msvc_compiler" $test_added_flags)
        test_tail_ldflags=$(common_gcc_flags_to_msvc \
            "$test_msvc_compiler" $test_tail_ldflags)
    fi
    test_cmdline="$test_cmdline $test_added_flags"
    if [ "$test_msvc_compiler" = cl ]; then
        test_cmdline="$test_cmdline /Fe$test_exe $test_src"
    else
        test_cmdline="$test_cmdline -o $test_exe $test_src"
    fi
    if [ "$test_use_cbase_archive" != 0 ]; then
        test_cmdline="$test_cmdline $test_cbase_archive"
    fi
    test_cmdline="$test_cmdline $test_tail_ldflags"

    trace_on
    $test_cmdline < /dev/null
    compiled=$?
    trace_off
    if [ $compiled ]; then
        if [ "$test_run_after_compile" != 0 ] \
                && ! common_test_run_binary "$test_exe"; then
            common_test_debugger "$test_exe"
            exit 1
        fi
    else
        exit 1
    fi

    return 0
}

common_test () {
    TEST_FILTER=${1:-}
    if [ "$#" -gt 0 ]; then
        shift
    fi

    if [ "$#" -eq 0 ]; then
        if [ "${TEST_SOURCES+set}" = set ]; then
            # shellcheck disable=SC2086
            set -- $TEST_SOURCES
        else
            set -- .
        fi
    fi

    test_roots=
    for test_root do
        if [ -e "$test_root" ]; then
            test_roots="$test_roots $test_root"
        fi
    done

    if [ -z "$test_roots" ]; then
        return 0
    fi

    if [ -z "${TEST_WINDOWS_SOURCE_PATTERN:-}" ]; then
        TEST_WINDOWS_SOURCE_PATTERN='.*windows\.c$'
    fi

    common_test_prepare_cbase_archive

    {
        if [ -n "${TEST_MAXDEPTH:-}" ]; then
            # shellcheck disable=SC2086
            find $test_roots -maxdepth "$TEST_MAXDEPTH" -iname "*.c"
        else
            # shellcheck disable=SC2086
            find $test_roots -iname "*.c"
        fi
    } | sort | while read -r test_src; do
        trace_off

        if ! common_test_source_matches_filter "$test_src" "$TEST_FILTER"; then
            continue
        fi

        if common_test_source_is_excluded "$test_src"; then
            continue
        fi

        common_test_compile_and_run_source "$test_src"
    done

    return 0
}

common_build_tags () {
    if [ "$#" -eq 0 ]; then
        set -- .
    fi

    if common_command_exists ctags; then
        trace_on
        find . -type f -iname "tags" -delete
        find "$@" -iname "*.[ch]" -print0 \
            | xargs -0 ctags --kinds-C=+l+d || true
        trace_off
    fi

    if [ -f tags ] && common_command_exists vtags.sed; then
        trace_on
        vtags.sed tags | sort | uniq > .tags.vim || true
        trace_off
    fi

    if [ -d "src/" ]; then
        if [ -f tags ]; then
            trace_on
            ln -f tags      src
            trace_off
        fi
        if [ -f .tags.vim ]; then
            trace_on
            ln -f .tags.vim src
            trace_off
        fi

        for dir in *; do
            if [ "$dir" = "cbase" ]; then
                continue
            fi
            if [ $(find "$dir" -iname "*.c" | wc -l) -le 0 ]; then
                continue
            fi
            if [ ! -d "$dir" ]; then
                continue
            fi

            if [ -f tags ]; then
                trace_on
                ln -f tags      "$dir"
                trace_off
            fi
            if [ -f .tags.vim ]; then
                trace_on
                ln -f .tags.vim "$dir"
                trace_off
            fi
        done
    fi
}

common_install_file() {
    mode=$1
    src=$2
    dst=$3
    dst_dir=$(dirname "$dst")

    mkdir -p "$dst_dir"
    install -m "$mode" "$src" "$dst"
}

common_install_opt () {
    mode="$1"
    file="$2"
    dest="$3"

    if [ -f "$file" ]; then
        install "$mode" "$file" "$dest"
    elif [ -d "$file" ]; then
        install "$mode" "$dest"
        cp -rp "$file/." "$dest/"
    fi
}

common_uninstall_opt () {
    file="$1"
    dest="$2"

    if [ -e "$file" ]; then
        rm -rf "$dest"
    fi
}

COMMON_CDEPENDS_INTERFACE_VERSION="cdepends 1"
_common_cdepends_checked=0
_common_cdepends_bin=""
_common_cdepends_seq=0
# shellcheck disable=SC2034
COMMON_CDEPENDS_VERDICT=""
COMMON_CDEPENDS_PENDING=""

common_cdepends_resolve () {
    if [ "${_common_cdepends_checked:-0}" -eq 1 ]; then
        [ -n "$_common_cdepends_bin" ]
        return
    fi
    _common_cdepends_checked=1
    _common_cdepends_bin=""

    if [ -n "${CDEPENDS:-}" ]; then
        cdep_ver=$("$CDEPENDS" --version 2>/dev/null || true)
        if [ "$cdep_ver" != "$COMMON_CDEPENDS_INTERFACE_VERSION" ]; then
            error "Incompatible CDEPENDS binary (%s): expected '%s', got '%s'\n" \
                "$CDEPENDS" "$COMMON_CDEPENDS_INTERFACE_VERSION" "$cdep_ver"
            exit 1
        fi
        _common_cdepends_bin="$CDEPENDS"
        return 0
    fi

    if cdep_cand=$(command -v cdepends 2>/dev/null); then
        cdep_ver=$("$cdep_cand" --version 2>/dev/null || true)
        if [ "$cdep_ver" = "$COMMON_CDEPENDS_INTERFACE_VERSION" ]; then
            _common_cdepends_bin="$cdep_cand"
            return 0
        fi
    fi

    return 1
}

common_cdepends_compiler_profile () {
    case "$1" in
    *tcc*)
        printf '%s\n' tcc
        ;;
    cl|cl.exe|*/cl|*/cl.exe|*clang-cl*)
        printf '%s\n' msvc
        ;;
    *clang*|*"zig cc"*)
        printf '%s\n' clang
        ;;
    *gcc*|*g++*)
        printf '%s\n' gcc
        ;;
    esac
}

common_cdepends_os_profile () {
    case "$1" in
    *linux*|Linux)
        printf '%s\n' linux
        ;;
    *darwin*|*macos*|Darwin)
        printf '%s\n' macos
        ;;
    *windows*|*mingw*|*msvc*|MINGW*)
        printf '%s\n' windows
        ;;
    *freebsd*|FreeBSD)
        printf '%s\n' freebsd
        ;;
    *netbsd*|NetBSD)
        printf '%s\n' netbsd
        ;;
    *openbsd*|OpenBSD)
        printf '%s\n' openbsd
        ;;
    *cygwin*|*msys*|CYGWIN*|MSYS*)
        printf '%s\n' cygwin
        ;;
    *wasm*)
        printf '%s\n' wasm
        ;;
    esac
}

common_cdepends_check () {
    cdep_target=$1
    cdep_state=$2
    shift 2

    # shellcheck disable=SC2034
    COMMON_CDEPENDS_VERDICT=stale
    COMMON_CDEPENDS_PENDING=""

    if ! common_cdepends_resolve; then
        return 0
    fi

    if [ -n "$cdep_state" ]; then
        cdep_parent=$(dirname "$cdep_state")
    else
        cdep_parent=$(dirname "$cdep_target")
    fi
    mkdir -p "$cdep_parent"
    _common_cdepends_seq=$((_common_cdepends_seq + 1))
    cdep_pending="${cdep_parent}/.cdepends.$$.${_common_cdepends_seq}.pending"

    if [ -n "$cdep_state" ]; then
        cdep_verdict=$("$_common_cdepends_bin" check \
            --target "$cdep_target" --pending "$cdep_pending" \
            --state "$cdep_state" "$@")
    else
        cdep_verdict=$("$_common_cdepends_bin" check \
            --target "$cdep_target" --pending "$cdep_pending" "$@")
    fi

    case "$cdep_verdict" in
    current)
        # shellcheck disable=SC2034
        COMMON_CDEPENDS_VERDICT=current
        COMMON_CDEPENDS_PENDING=""
        ;;
    stale)
        # shellcheck disable=SC2034
        COMMON_CDEPENDS_VERDICT=stale
        COMMON_CDEPENDS_PENDING="$cdep_pending"
        ;;
    *)
        error "Unexpected cdepends verdict: %s\n" "$cdep_verdict"
        exit 1
        ;;
    esac
}

common_cdepends_record () {
    cdep_target=$1
    cdep_state=${2:-}

    if [ -z "${COMMON_CDEPENDS_PENDING:-}" ] \
            || [ -z "${_common_cdepends_bin:-}" ]; then
        return 0
    fi

    if [ -n "$cdep_state" ]; then
        "$_common_cdepends_bin" record \
            --target "$cdep_target" --pending "$COMMON_CDEPENDS_PENDING" \
            --state "$cdep_state"
    else
        "$_common_cdepends_bin" record \
            --target "$cdep_target" --pending "$COMMON_CDEPENDS_PENDING"
    fi
    COMMON_CDEPENDS_PENDING=""
}
