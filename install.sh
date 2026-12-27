#!/bin/bash
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export ROOT=$PWD
source versions.env
export RUSTUP_TOOLCHAIN=$RUST_VERSION
case ${1:-install} in
 --plan) exec python3 scripts/switch.py plan;;
 install|--build-only) ;;
 *) echo 'Usage: ./install.sh [--plan|--build-only]' >&2;exit 2;;
esac
export CACHE=$HOME/Library/Caches/flint
mkdir -p "$CACHE"
BUILD=$(mktemp -d "$CACHE/build.XXXXXXXX")
export BUILD
export PATH="$BUILD/tools/bin:$PATH"
echo "Build log $BUILD/build.log"
step(){
 echo "Running $1"
 "$@" >>"$BUILD/build.log" 2>&1 || { tail -15 "$BUILD/build.log" |cut -c1-240 >&2; exit 1; }
}
for task in preflight sources host guest stage;do step "scripts/$task";done
step python3 display/test_proxy.py
step python3 tests/switch_test.py
echo "Built $BUILD/release"
[[ ${1:-} != --build-only ]] || exit 0
step "$BUILD/metal"
step docker build --platform linux/arm64 -t flint-smoke:45 -f images/Fedora images
step docker save -o "$BUILD/smoke.tar" flint-smoke:45
unset PROBE_IMAGE
step tests/qualify "$BUILD"
exec python3 scripts/switch.py install
