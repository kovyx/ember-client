#!/bin/sh
# Saves what Ember renders as a PNG: shot.sh <out.png> ["dev command" ...]   (game must run with EMBER_DEV=1)
E=$HOME/.var/app/io.mrarm.mcpelauncher/data/mcpelauncher/ember
out=$1; shift; tmp=$E/.shot.ppm; rm -f "$tmp"
for c in "$@"; do echo "$c" >> $E/dev_cmd.tmp; done
echo "shot $tmp" >> $E/dev_cmd.tmp; mv $E/dev_cmd.tmp $E/dev_cmd
i=0; while [ ! -s "$tmp" ] && [ $i -lt 60 ]; do sleep 0.25; i=$((i+1)); done; sleep 0.3
python3 -c "from PIL import Image; Image.open('$tmp').save('$out')" && rm -f "$tmp" && echo "saved $out"
