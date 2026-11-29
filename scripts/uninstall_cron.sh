#!/usr/bin/env bash

if current="$(LC_ALL=C crontab -l 2>&1)"; then
    :
elif [[ "$current" == "no crontab for $(id -un)" ]]; then
    echo "No cron jobs installed"
    exit 0
else
    echo "$current" >&2
    exit 1
fi

if ! grep -q '# linux-system-monitor$' <<< "$current"; then
    echo "Monitor cron job is not installed"
    exit 0
fi

if printf '%s\n' "$current" | sed '/# linux-system-monitor$/d' | crontab -; then
    echo "Monitor cron job removed successfully"
else
    echo "Failed to remove cron job" >&2
    exit 1
fi
