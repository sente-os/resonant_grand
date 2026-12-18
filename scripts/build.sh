#!/bin/bash
# Builds the package as CI does, on Linux, in a container: scripts/build.sh
# SYSTEM, a system one of sente-os/packages' targets. The package is left in
# out/SYSTEM/packages. PACKAGES is a checkout of sente-os/packages, whose
# toolchain is in the volume CROSS_WORK; nothing is written to either. What is
# downloaded is kept in out/archives.
set -euo pipefail
cd "$(dirname "$0")/.."
system=${1:?airos-arm64 or haiku-x86_64}
packages=$(realpath "${PACKAGES:-../packages}")
work=${CROSS_WORK:-sente-packages-ubuntu}
[ -f "$packages/cross/targets/$system" ] || { echo "No system $system in $packages/cross/targets." >&2; exit 1; }
source=out/source/$system
rm -rf "$source"
mkdir -p "$source/resonant_grand" out/archives "out/$system"
cp -R package "$source/resonant_grand/"
image=$(cd "$packages" && . cross/image.sh && echo "$image")
step() { # <argument of podman>... -- <step> <argument>...
	local options=()
	while [ "$1" != -- ]; do options+=("$1"); shift; done
	shift
	podman run --rm -e TARGET="$system" -v "$packages:/repo:ro" -v "$PWD/$source:/repo/src:ro" \
		-v "$work:/work:O" -v "$PWD/out/$system:/out" ${options[@]+"${options[@]}"} "$image" bash "$@"
}
[ -f "out/$system/sysroot.tar" ] || step -- /repo/cross/sysroot.sh
step -v "$PWD/out/archives:/work/archives" -- /repo/cross/app.sh resonant_grand
rm -rf "$source"
