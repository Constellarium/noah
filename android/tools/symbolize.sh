#!/usr/bin/env bash
# Turn the NOAH-CRASH backtrace in a noah-log.txt into function/file:line,
# using the unstripped libraries android/build.sh keeps in
# android/build/symbols/<abi>/. The log must come from the APK that the last
# build produced (the build id is checked).
#
# usage: android/tools/symbolize.sh noah-log.txt
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SYMS="$HERE/../build/symbols"
LOG="${1:?usage: symbolize.sh noah-log.txt}"

ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}"
NDK="${ANDROID_NDK_HOME:-$(ls -d "$ANDROID_HOME"/ndk/* 2>/dev/null | sort -V | tail -n 1)}"
ADDR2LINE="$(ls "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-addr2line 2>/dev/null | head -n 1)"
ADDR2LINE="${ADDR2LINE:-addr2line}"

abi="$(sed -n 's/^NOAH: .* abi=\([^ ]*\).*/\1/p' "$LOG" | tail -n 1)"
logged_id="$(sed -n 's/^NOAH: .* build-id=\([0-9a-f]*\).*/\1/p' "$LOG" | tail -n 1)"
[[ -n "$abi" ]] || { echo "No 'NOAH: ... abi=' line in $LOG" >&2; exit 1; }

lib="$SYMS/$abi/libmain.so"
[[ -f "$lib" ]] || { echo "No symbols for $abi in $SYMS" >&2; exit 1; }
if [[ -n "$logged_id" ]]; then
    have_id="$(cat "$SYMS/$abi/libmain.so.build-id" 2>/dev/null || true)"
    if [[ "$have_id" != "$logged_id" ]]; then
        echo "warning: log is from build $logged_id, symbols are from ${have_id:-unknown}" >&2
    fi
fi

grep -E '^NOAH-CRASH' "$LOG" | while IFS= read -r line; do
    if [[ "$line" =~ ^NOAH-CRASH\ \#([0-9]+)\ ([^+ ]+)\+(0x[0-9a-f]+) ]]; then
        so="${BASH_REMATCH[2]}"; off="${BASH_REMATCH[3]}"
        if [[ -f "$SYMS/$abi/$so" ]]; then
            where="$("$ADDR2LINE" -f -i -C -e "$SYMS/$abi/$so" "$off" | paste -sd ' ' | sed 's| /[^ ]*/noah/| |g')"
            echo "#${BASH_REMATCH[1]} $so+$off  $where"
        else
            echo "$line"
        fi
    else
        echo "$line"
    fi
done
