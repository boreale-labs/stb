#!/bin/sh
# Compiles the headers that Boréale uses, alone and with their implementation, in C99 and
# in C++23, warnings being errors. CC is the compiler (gcc, clang).
set -eu
cd "$(dirname "$0")/.."
cc=${CC:-cc}

compile() { # language, standard, what to say; the source on stdin
    "$cc" -x "$1" "-std=$2" -Wall -Werror -I. -c - -o /dev/null
    echo "ok: $3, $2"
}

for name in stb_image stb_image_write stb_truetype; do
    macro=$(echo "$name" | tr '[:lower:]' '[:upper:]')_IMPLEMENTATION
    for mode in "c c99" "c++ c++23"; do
        # shellcheck disable=SC2086 # two words: the language and its standard
        set -- $mode
        printf '#include "%s.h"\n' "$name" | compile "$1" "$2" "$name.h alone"
        printf '#define %s\n#include "%s.h"\n' "$macro" "$name" | compile "$1" "$2" "$name.h"
    done
done
