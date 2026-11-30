#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
for optimization in O2 O3; do
    native_bin="$(mktemp "/tmp/visions-prng-${optimization}-XXXXXX")"
    trap 'rm -f -- "$native_bin"' EXIT
    logfile="native-${optimization,,}.log"
    {
        printf 'HOST_ONLY optimization=%s sanitizers=address,undefined\n' "$optimization"
        g++ --version
        g++ -std=c++17 "-${optimization}" -Wall -Wextra -Wpedantic -Werror \
            -fsanitize=address,undefined -fno-omit-frame-pointer \
            prng_kernels.cpp native_check.cpp -o "$native_bin"
        "$native_bin"
    } > "$logfile" 2>&1
    cat -- "$logfile"
    rm -f -- "$native_bin"
    trap - EXIT
done
