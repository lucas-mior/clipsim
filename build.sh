#!/bin/sh -e

# shellcheck disable=SC2086

dir=$(dirname "$(readlink -f "$0")")
cd "$dir" || exit

# shellcheck source=./cbase/common.sh
. "./cbase/common.sh"

script=$(basename "$0")

common_build_parse_args "$@"

case "$mode" in
build|callgrind|check|cross|debug|debug-fast|fast_feedback|perf)
    ;;
install|test|test_all|uninstall|valgrind)
    ;;
*)
    common_build_unknown_mode
    ;;
esac
cross="$target"

common_build_print_invocation "$script"

if [ "$mode" = perf ]; then
    if [ "$(uname -s)" != Linux ]; then
        error "perf mode requires Linux.\n"
        exit 1
    fi
    if ! common_command_exists perf; then
        error "perf is required for perf mode.\n"
        exit 1
    fi
fi
PREFIX="${PREFIX:-/usr/local}"
DESTDIR="${DESTDIR:-/}"

project=$(common_get_program "$0")
exe="bin/$project"
mkdir -p "$(dirname "$exe")"

CC=$(common_get_compiler "$mode")

CPPFLAGS="$CPPFLAGS -I cbase"

CFLAGS="$CFLAGS -std=c11"
CFLAGS="$CFLAGS -Wfatal-errors"

CPPFLAGS="$CPPFLAGS $(pkg-config x11 --cflags)"
CPPFLAGS="$CPPFLAGS $(pkg-config xfixes --cflags)"
CPPFLAGS="$CPPFLAGS $(pkg-config xi --cflags)"
CPPFLAGS="$CPPFLAGS $(pkg-config libmagic --cflags)"

LDFLAGS="$LDFLAGS $(pkg-config x11 --libs)"
LDFLAGS="$LDFLAGS $(pkg-config xfixes --libs)"
LDFLAGS="$LDFLAGS $(pkg-config xi --libs)"
LDFLAGS="$LDFLAGS $(pkg-config libmagic --libs)"
LDFLAGS="$LDFLAGS -lm"

case "$mode" in
fast_feedback)
    ;;
test)
    CFLAGS="$CFLAGS -g3 -DDEBUGGING=1"
    ;;
debug)
    CFLAGS="$CFLAGS -g3"
    CPPFLAGS="$CPPFLAGS -DDEBUGGING=1"
    ;;
debug-fast)
    CFLAGS="$CFLAGS -g2 -O2 -flto -march=native -ftree-vectorize"
    CFLAGS="$CFLAGS -fsanitize-trap=undefined"
    CPPFLAGS="$CPPFLAGS -DDEBUGGING=1"
    ;;
valgrind)
    CFLAGS="$CFLAGS -g3 -Og -ftree-vectorize"
    CPPFLAGS="$CPPFLAGS -DDEBUGGING=1"
    ;;
callgrind)
    CFLAGS="$CFLAGS -g3 -O2 -ftree-vectorize"
    CPPFLAGS="$CPPFLAGS"
    ;;
check)
    (
        common_build_run_analyzers build
    )
    echo "static analysis finished."
    exit
    ;;
build|perf)
    CFLAGS="$CFLAGS -O2 -flto -march=native -ftree-vectorize"
    if [ "$mode" = perf ]; then
        CFLAGS="$CFLAGS -fno-omit-frame-pointer -g"
    fi
    ;;
cross)
    common_build_cross_all
    CFLAGS="$CFLAGS -O2"
    ;;
esac

if [ "$mode" = "cross" ]; then
    CC="zig cc"
    CFLAGS="$CFLAGS -target $cross"

    case $cross in
    x86_64-macos|aarch64-macos)
        CFLAGS="$CFLAGS -fno-lto"
        LDFLAGS="$LDFLAGS -lpthread"
        ;;
    *windows*)
        exe="bin/$project.exe"
        ;;
    *)
        LDFLAGS="$LDFLAGS -lpthread"
        ;;
    esac
else
    LDFLAGS="$LDFLAGS -lpthread"
fi

case "$mode" in
uninstall)
    trace_on
    rm -f ${DESTDIR}${PREFIX}/bin/${project}
    rm -f ${DESTDIR}${PREFIX}/man/man1/${project}.1
    rm -f ${DESTDIR}${PREFIX}/share/fish/vendor_completions.d/${project}.fish
    rm -f ${DESTDIR}${PREFIX}/share/bash-completion/completions/${project}
    rm -f ${DESTDIR}${PREFIX}/share/zsh/site-functions/_${project}
    rm -f ${DESTDIR}${PREFIX}/share/licenses/${project}/LICENSE
    exit
    ;;
install)
    if [ ! -f bin/$project ]; then
        $0 build
    fi
    trace_on
    install -Dm755 bin/${project}              ${DESTDIR}${PREFIX}/bin/${project}
    install -Dm644 ${project}.1                ${DESTDIR}${PREFIX}/man/man1/${project}.1
    install -Dm644 completions/${project}.fish ${DESTDIR}${PREFIX}/share/fish/vendor_completions.d/${project}.fish
    install -Dm644 completions/${project}.bash ${DESTDIR}${PREFIX}/share/bash-completion/completions/${project}
    install -Dm644 completions/${project}.zsh  ${DESTDIR}${PREFIX}/share/zsh/site-functions/_${project}
    install -Dm644 LICENSE                     ${DESTDIR}${PREFIX}/share/licenses/${project}/LICENSE
    exit
    ;;
test)
    TEST_EXCLUDE_PATTERN='(^|/)tests/|cbase' \
        common_test "$target"
    if command -v bash >/dev/null 2>&1; then
        tests/test.bash
    fi
    exit
    ;;
test_all)
    ;;
fast_feedback)
    trace_on
    $CC $CPPFLAGS $CFLAGS main.c -o "$exe" $LDFLAGS && "$exe"
    trace_off
    ;;
build|callgrind|cross|debug|debug-fast|perf|valgrind)
    common_build_tags

    trace_on
    $CC $CPPFLAGS $CFLAGS -o ${exe} main.c $LDFLAGS
    trace_off
    ;;
esac

case "$mode" in
valgrind)
    vg_flags="--error-exitcode=1 --errors-for-leak-kinds=all"
    vg_flags="$vg_flags --leak-check=full --show-leak-kinds=all"

    trace_on
    valgrind $vg_flags -s --tool=memcheck $dir/bin/clipsim -d
    trace_off
    exit
    ;;
callgrind)
    trace_on
    out="callgrind-$(date +%s).callgrind"
    valgrind --tool=callgrind --callgrind-out-file="$out" bin/clipsim --daemon
    kcachegrind "$out"
    trace_off
    exit
    ;;
esac

trace_off
if [ "$mode" = "test_all" ]; then
    common_build_test_all "debug build test" gcc tcc clang "zig cc"
fi

if [ "$mode" = perf ]; then
    perf_exe="$exe"
    perf_base=${perf_exe##*/}
    shift
    perf_out=${PERF_OUT:-${perf_base}.perf}
    perf_flags=${PERF_FLAGS:--F 999 -e cycles:u --call-graph fp}
    perf_stat_flags=${PERF_STAT_FLAGS:--r 2 -d -d}
    mkdir -p "$(dirname "$perf_out")"
    rm -f "$perf_out.data" "$perf_out.flat.txt" \
        "$perf_out.inclusive.txt" "$perf_out.callgraph.txt"

    trace_on
    perf record $perf_flags -o "$perf_out.data" \
        -- "$perf_exe" $PERF_ARGS "$@"
    perf report --stdio -i "$perf_out.data" --no-children \
        --sort=dso,symbol --percent-limit=0.1 -g none \
        > "$perf_out.flat.txt"
    perf report --stdio -i "$perf_out.data" --children \
        --sort=dso,symbol --percent-limit=0.5 -g none \
        > "$perf_out.inclusive.txt"
    perf report --stdio -i "$perf_out.data" --children \
        --percent-limit=1 -g graph,0.5,caller \
        > "$perf_out.callgraph.txt"
    trace_off
    printf '%s\n' "$perf_out.data" "$perf_out.flat.txt" \
        "$perf_out.inclusive.txt" "$perf_out.callgraph.txt"
    symbols=$(awk -v dso="$perf_base" '
        $1 ~ /^[0-9]+(\.[0-9]+)?%$/ && $2 == dso && \
                $3 == "[.]" && \
                $4 ~ /^[[:alpha:]_][[:alnum:]_.]*$/ {
            print $4
            if (++count == 10) exit
        }
    ' "$perf_out.flat.txt")
    for symbol in $symbols; do
        annotation="$perf_out.$symbol.annotate.txt"
        perf annotate --stdio --source -i "$perf_out.data" \
            "$symbol" > "$annotation"
        printf '%s\n' "$annotation"
    done

    if [ "${PERF_STAT:-1}" != 0 ]; then
        rm -f "$perf_out.stat.txt"
        trace_on
        perf stat $perf_stat_flags -o "$perf_out.stat.txt" \
            -- "$perf_exe" $PERF_ARGS "$@"
        trace_off
        echo "$perf_out.stat.txt"
    fi
fi
