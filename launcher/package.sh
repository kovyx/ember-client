#!/bin/sh
# Builds and packs dist/ember-launcher-linux-x86_64.tar.gz (used by the GitHub release workflow).
set -e
cd "$(dirname "$0")"
sh build.sh
rm -rf ../dist/ember-launcher && mkdir -p ../dist/ember-launcher
cp ../build/ember-launcher install.sh uninstall.sh ember-launcher.png README.txt ../dist/ember-launcher/ && cp fonts/OFL.txt ../dist/ember-launcher/FONT-LICENSE.txt
chmod 755 ../dist/ember-launcher/ember-launcher ../dist/ember-launcher/*.sh
tar -C ../dist -czf ../dist/ember-launcher-linux-x86_64.tar.gz ember-launcher
echo "packed dist/ember-launcher-linux-x86_64.tar.gz"
