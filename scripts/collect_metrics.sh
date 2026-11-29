#!/usr/bin/env bash

projectDir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)" || exit 1

monitor="$projectDir/build/monitor"
duration=5
interval=500
output="$projectDir/build/metrics-report.csv"
recipient="${1:-$(id -un)}"

if "$monitor" --duration "$duration" --interval "$interval" --output "$output" > /dev/null; then
    echo "Metrics collected successfully"
else
    echo "Failed to collect metrics" >&2
    exit 1
fi

if [[ ! -s "$output" ]] || [[ $(wc -l < "$output") -le 1 ]]; then
    echo "CSV file is missing or contains no metrics" >&2
    exit 1
fi

if echo "System monitoring report" | mail -s "Linux System Monitor" -A "$output" -- "$recipient"; then
    echo "Report submitted successfully"
else
    echo "Failed to send report" >&2
    exit 1
fi
