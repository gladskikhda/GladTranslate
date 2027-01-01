#!/bin/sh
# One-command verification: configure -> build -> test -> format -> boundary -> lint.
#
#   scripts/check.sh                  build + test (+ format + lint if available)
#   scripts/check.sh --configure      re-configure the build tree first
#   scripts/check.sh --no-tests       build only
#   scripts/check.sh --no-format      skip the clang-format check
#   scripts/check.sh --no-lint        skip the QML lint
#   scripts/check.sh --format-only    format + boundary (+ python tests if present), no Qt needed
#
# Environment:
#   BUILD_DIR   build tree to use            (default: build)
#   JOBS        parallel build/test jobs     (default: 8, or nproc)
#   QT_PREFIX   CMAKE_PREFIX_PATH for a fresh configure
#                                            (default: ~/Qt/6.10.3/macos)
#   BUILD_TYPE  CMAKE_BUILD_TYPE             (default: Debug)

set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)

BUILD_DIR=${BUILD_DIR:-"$ROOT/build"}
BUILD_TYPE=${BUILD_TYPE:-Debug}
QT_PREFIX=${QT_PREFIX:-"$HOME/Qt/6.10.3/macos"}

if command -v nproc >/dev/null 2>&1; then
    JOBS=${JOBS:-$(nproc)}
else
    JOBS=${JOBS:-8}
fi

DO_CONFIGURE=0
DO_BUILD=1
DO_TESTS=1
DO_PYTHON=1
DO_FORMAT=1
DO_LINT=1

for arg in "$@"; do
    case "$arg" in
        --configure)   DO_CONFIGURE=1 ;;
        --no-tests)    DO_TESTS=0; DO_PYTHON=0 ;;
        --no-format)   DO_FORMAT=0 ;;
        --no-lint)     DO_LINT=0 ;;
        --format-only) DO_CONFIGURE=0; DO_BUILD=0; DO_TESTS=0; DO_LINT=0 ;;
        -h|--help)     sed -n '2,/^$/p' "$0"; exit 0 ;;
        *)             echo "check.sh: unknown option '$arg' (try --help)" >&2; exit 2 ;;
    esac
done

say() { printf '\n=== %s\n' "$*"; }

if [ "$DO_CONFIGURE" -eq 1 ] || { [ "$DO_BUILD" -eq 1 ] && [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; }; then
    say "Configuring $BUILD_DIR ($BUILD_TYPE, Qt: $QT_PREFIX)"
    GEN_ARGS=""
    if [ "$(uname -s)" = "Darwin" ] && [ -z "${CMAKE_GENERATOR:-}" ]; then
        GEN_ARGS="-G Unix Makefiles"
    fi
    if [ -d "$QT_PREFIX" ]; then
        if [ -n "$GEN_ARGS" ]; then
            cmake -S "$ROOT" -B "$BUILD_DIR" -G "Unix Makefiles" \
                  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
                  -DCMAKE_PREFIX_PATH="$QT_PREFIX" \
                  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
        else
            cmake -S "$ROOT" -B "$BUILD_DIR" \
                  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
                  -DCMAKE_PREFIX_PATH="$QT_PREFIX" \
                  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
        fi
    else
        echo "check.sh: QT_PREFIX '$QT_PREFIX' does not exist; configuring with" \
             "Qt from the system (set QT_PREFIX to override)" >&2
        if [ -n "$GEN_ARGS" ]; then
            cmake -S "$ROOT" -B "$BUILD_DIR" -G "Unix Makefiles" \
                  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
                  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
        else
            cmake -S "$ROOT" -B "$BUILD_DIR" \
                  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
                  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
        fi
    fi
elif [ "$DO_BUILD" -eq 1 ]; then
    say "Reusing configured build tree: $BUILD_DIR"
fi

if [ "$DO_PYTHON" -eq 1 ] && [ -d "$ROOT/scripts/tests" ]; then
    say "Running python tests"
    if command -v python3 >/dev/null 2>&1; then
        (cd "$ROOT" && python3 -m unittest discover -s scripts/tests -v)
    else
        echo "python3 not installed — SKIPPED" >&2
    fi
fi

if [ "$DO_BUILD" -eq 1 ]; then
    say "Building (jobs: $JOBS)"
    cmake --build "$BUILD_DIR" -j "$JOBS"
fi

if [ "$DO_TESTS" -eq 1 ]; then
    say "Running tests"
    ctest --test-dir "$BUILD_DIR" -j "$JOBS" --output-on-failure
else
    say "Tests skipped"
fi

if [ "$DO_FORMAT" -eq 1 ]; then
    say "Checking formatting"
    if command -v clang-format >/dev/null 2>&1; then
        FORMAT_LIST="${TMPDIR:-/tmp}/gladtranslate-format-files.txt"
        find "$ROOT/src" "$ROOT/tests" "$ROOT/extern" \( -name '*.cpp' -o -name '*.h' \) > "$FORMAT_LIST"
        if [ -s "$FORMAT_LIST" ]; then
            xargs clang-format --dry-run --Werror < "$FORMAT_LIST"
        fi
        rm -f "$FORMAT_LIST"
        echo "clang-format: clean"
    else
        echo "clang-format not installed — SKIPPED (install LLVM to gate this)" >&2
    fi
fi

say "Checking gladllm boundary"
leak=$(grep -rnE '#include "(config|core|models|app|runtime)/' "$ROOT/extern/gladllm" || true)
[ -z "$leak" ] || { echo "gladllm includes a GladTranslate header:" >&2; echo "$leak" >&2; exit 1; }
echo "gladllm boundary: clean"

say "Checking gladui boundary"
ui_leak=$(grep -rnE '#include "(config|core|models|app|runtime)/' "$ROOT/extern/gladui" || true)
[ -z "$ui_leak" ] || { echo "gladui includes a GladTranslate header:" >&2; echo "$ui_leak" >&2; exit 1; }
echo "gladui boundary: clean"

if [ "$DO_LINT" -eq 1 ]; then
    say "Linting QML"
    QMLLINT=""
    if [ -x "$QT_PREFIX/bin/qmllint" ]; then
        QMLLINT="$QT_PREFIX/bin/qmllint"
    else
        QMLLINT=$(command -v qmllint || true)
    fi
    if [ -z "$QMLLINT" ]; then
        echo "qmllint not found — SKIPPED" >&2
    elif [ ! -d "$ROOT/src/qml" ] || [ ! -f "$BUILD_DIR/src/GladTranslate/qmldir" ]; then
        echo "the GladTranslate QML module is not built (no $BUILD_DIR/src/GladTranslate/qmldir) — SKIPPED" >&2
    else
        LIST="${TMPDIR:-/tmp}/gladtranslate-qmllint-files.txt"
        find "$ROOT/src/qml" -name '*.qml' | sort > "$LIST"
        if [ ! -s "$LIST" ]; then
            echo "no QML files found under src/qml — SKIPPED" >&2
        elif ! (cd "$ROOT" && xargs "$QMLLINT" --max-warnings 0 -I "$BUILD_DIR/src" -I "$BUILD_DIR/extern/gladui" < "$LIST") > "${TMPDIR:-/tmp}/gladtranslate-qmllint.log" 2>&1; then
            cat "${TMPDIR:-/tmp}/gladtranslate-qmllint.log"
            echo "qmllint reported problems (see above)" >&2
            exit 1
        else
            echo "qmllint: clean"
        fi
        rm -f "$LIST"
    fi
fi

say "OK"
