#!/bin/sh
# Builds Ember and makes the release archives in release/dist/: .zip and .tar.gz with the mod, scripts and docs.
set -e
cd "$(dirname "$0")/.."
V=${1:-2.0}
./build.sh
P=release/dist/ember-client-$V
mkdir -p "$P"
cp build/libember_client.so scripts/install.sh scripts/uninstall.sh THIRD_PARTY_LICENSES.txt LICENSE "$P/"
cp scripts/README.txt "$P/README.txt"
tar -C release/dist -czf "release/dist/ember-client-$V-linux-x86_64.tar.gz" "ember-client-$V"
python3 - "$V" <<'PY'
import os, sys, zipfile
v = sys.argv[1]; d = 'release/dist'; root = 'ember-client-' + v
with zipfile.ZipFile(f'{d}/{root}-linux-x86_64.zip', 'w', zipfile.ZIP_DEFLATED) as z:
    for f in sorted(os.listdir(f'{d}/{root}')):
        i = zipfile.ZipInfo(f'{root}/{f}'); i.compress_type = zipfile.ZIP_DEFLATED
        i.external_attr = (0o755 if f.endswith(('.sh', '.so')) else 0o644) << 16
        z.writestr(i, open(f'{d}/{root}/{f}', 'rb').read())
PY
sha256sum release/dist/*.zip release/dist/*.tar.gz
