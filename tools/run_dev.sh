#!/bin/sh
# Starts Minecraft with Ember's test hook on (EMBER_DEV=1); usage: run_dev.sh [EMBER_OPEN value] [log file]
D=$HOME/.var/app/io.mrarm.mcpelauncher/data/mcpelauncher
LOG=${2:-/tmp/ember_dev.log}
exec flatpak run --env=EMBER_OPEN=${1:-none} --env=EMBER_DEV=1 --command=mcpelauncher-client io.mrarm.mcpelauncher \
  -dg $D/versions/1.26.62.1 -m $D/mods/mcpelauncher-updates/1.26.45.1/x86_64/ > "$LOG" 2>&1
