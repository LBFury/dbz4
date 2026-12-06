#!/bin/sh
# Igual que rb1.sh, pero guarda las mediciones de rendimiento en logs/deck.csv.
cd "$(dirname "$(readlink -f "$0")")" || exit 1
exec sh ./rb1.sh --perf_log_csv=logs/deck.csv "$@"
