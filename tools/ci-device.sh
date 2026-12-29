#!/usr/bin/env bash
# Public input set only. Both prerelease checks and the Hub builder use this path.
set -euo pipefail
git submodule update --init --recursive
mkdir -p build
if [[ -z "${AC79_SDK:-}" ]]; then
  export AC79_SDK="$PWD/build/sdk"
  git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git "$AC79_SDK"
fi
test "$(git -C "$AC79_SDK" rev-parse HEAD)" = d179b4484759423312073f5fbb232501aa491047
python3 -m pip install 'Pillow==13.0.0'
sudo apt-get install -y libfribidi0
curl -fsSL --retry 3 https://github.com/jvitkauskas/pi32v2-llvm/releases/download/pi32v2-23.1.8-4/pi32v2-llvm-23.1.8-4-linux-x64.tar.xz -o build/compiler.tar.xz
echo '9139a1a850f2af8a25539ebe57a7aa9e8c43c4de681c036d83037bd9eac4d9f4  build/compiler.tar.xz' | sha256sum -c -
tar -xJf build/compiler.tar.xz -C build
export FM1B_OPEN_TC="$PWD/build/pi32v2-llvm-23.1.8-4-linux-x64/bin"
git clone --no-checkout https://github.com/jvitkauskas/m-flasher.git build/m-flasher
git -C build/m-flasher checkout --detach 018e3de02f7395f576a5b49f183102e045d09535
python3 -B build.py device | tee build/link.txt
grep -q 'no 64-bit multiply inlined beside a load' build/link.txt
git diff --exit-code -- firmware.json
node tests/package.mjs
python3 -B tools/release.py package
(cd build/release && sha256sum -c SHA256SUMS)
