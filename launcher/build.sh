#!/bin/sh
# Builds Ember Launcher. Needs only gcc; X11 and EGL are loaded at runtime.
set -e
cd "$(dirname "$0")"
mkdir -p ../build
gcc -O2 -std=gnu11 -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -Wno-misleading-indentation -Wno-format-truncation \
    -o ../build/ember-launcher launcher.c -ldl -lm -lpthread "$@"
echo "built build/ember-launcher"
