#!/usr/bin/env bash

projectDir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)" || exit 1

if [[ ! -x "$projectDir/build/monitor" ]]; then
    echo "Build the monitor before installing cron" >&2
    exit 1
fi

if current="$(LC_ALL=C crontab -l 2>&1)"; then
    :
elif [[ "$current" == "no crontab for $(id -un)" ]]; then
    current=""
else
    echo "$current" >&2
    exit 1
fi

job="0 */6 * * * /bin/bash '$projectDir/scripts/collect_metrics.sh' >> '$projectDir/build/cron.log' 2>&1 # linux-system-monitor"

if {
    printf '%s\n' "$current" | sed '/# linux-system-monitor$/d'
    printf '%s\n' "$job"
} | crontab -; then
    echo "Cron job installed successfully"
else
    echo "Failed to install cron job" >&2
    exit 1
fi
