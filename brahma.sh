#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================================================================
# Variables

BRAHMA_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/"
INTERMEDIATE_DIR=""
SELF_DEBUG=0
ORIGINAL_ARGS=( "$@" )

# ==============================================================================================================================
# Parse Args (everything else is for the build tool, which gets all the args)

while [[ $# -gt 0 ]]; do
    if [[ "$1" == "--" ]]; then
        break # everything after this is forwarded to the program run with -run

    elif [[ "$1" == "-debug_build_tool" ]]; then
        SELF_DEBUG=1
        shift

    elif [[ "$1" == "-quick" ]]; then # next to the sources, as brahma.h decides
        if [[ -d "$2" ]]; then INTERMEDIATE_DIR="$2/Intermediate/__Brahma"; else INTERMEDIATE_DIR="$(dirname "$2")/Intermediate/__Brahma"; fi
        shift 2

    elif [[ "$1" == "-intermediate_output" ]]; then
        INTERMEDIATE_DIR="$2"
        shift 2

    else
        shift
    fi
done

# ==============================================================================================================================
# Process Parsed Args

if [[ -z "$INTERMEDIATE_DIR" ]]; then
    echo "ERROR: No intermediate output directory specified with -intermediate_output. Use as: *.sh -intermediate_output <dir>."
    exit 1
fi

mkdir -p "$INTERMEDIATE_DIR"

OUTPUT="${INTERMEDIATE_DIR}/brahma"
BUILT_HEADER="${INTERMEDIATE_DIR}/brahma_built.h"
BUILT_CFG="${INTERMEDIATE_DIR}/brahma_built.cfg"
CFG="debug_build_tool=${SELF_DEBUG}"

# ==============================================================================================================================
# Build (only when Brahma.h or the build settings differ from the last successful build)

if [[ -x "$OUTPUT" && -f "$BUILT_HEADER" && -f "$BUILT_CFG" ]] \
    && cmp -s "${BRAHMA_ROOT}Brahma.h" "$BUILT_HEADER" \
    && [[ "$(cat "$BUILT_CFG")" == "$CFG" ]]; then
    echo "Brahma is up to date \`${OUTPUT}\`."
else
    # a failed build leaves no copy, so the next run builds again
    rm -f "$BUILT_HEADER" "$BUILT_CFG"

    if [[ $SELF_DEBUG -eq 1 ]]; then
        OPT_FLAGS="-DDEBUG -g -O0"
    else
        OPT_FLAGS="-DNDEBUG -O2"
    fi

    # the lib/pkg dll calls back into the executable, so it exports its symbols
    if [[ "$OSTYPE" == "darwin"* ]]; then
        CC_CMD="clang"
        LINK_FLAGS="-Wl,-export_dynamic"
    else
        CC_CMD="gcc"
        LINK_FLAGS="-rdynamic -ldl -pthread" # dlopen & co., for brahma_load_dynamic_library; pthreads for the job system
    fi

    # an absolute path to Brahma.h, since the build tool includes it (as __FILE__) in the lib/pkg dll's unit
    if ! $CC_CMD -Wall -Werror -std=c17 $OPT_FLAGS -ffast-math -DBRAHMA_EXEC -x c "${BRAHMA_ROOT}Brahma.h" -o "${OUTPUT}" $LINK_FLAGS; then
        echo "Brahma failed to compile."
        exit 1
    fi

    cp "${BRAHMA_ROOT}Brahma.h" "$BUILT_HEADER"
    echo "$CFG" > "$BUILT_CFG"

    echo "Brahma compiled to \`${OUTPUT}\`."
fi

# ==============================================================================================================================
# Run

if [[ $SELF_DEBUG -eq 1 ]]; then
    echo "Brahma built in self-debug mode, please run the generated executable '${OUTPUT}' in a debugger."
    exit 0
fi

# with -run, the exit code is the program's own (once the build succeeds), so pass it through untouched
EXIT_CODE=0
"${OUTPUT}" "${ORIGINAL_ARGS[@]}" || EXIT_CODE=$?
if [[ $EXIT_CODE -ne 0 ]]; then
    echo "Brahma build-process failed (exit code ${EXIT_CODE})."
fi
exit $EXIT_CODE
