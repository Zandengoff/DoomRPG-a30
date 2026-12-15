#!/usr/bin/env bash
# ============================================================================
# DoomRPG -> Miyoo A30 cross build.
#
# Configures (unless --configure-only is given) and builds DoomRPG inside the
# a30-toolchain image, then strips the binary into build/a30/doomrpg.stripped.
#
# Requirements:
#   * Docker
#   * the a30-toolchain image (see port/miyooa30/README.md)
#
# Usage:
#   port/miyooa30/build.sh                  # configure + build
#   port/miyooa30/build.sh --configure-only # configure step only
#   A30_BUILD_DIR=/tmp/doomrpg-a30 port/miyooa30/build.sh
# ============================================================================
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="$(cd "${HERE}/../.." && pwd)"
BUILD_DIR="${A30_BUILD_DIR:-${SRC_DIR}/build/a30}"
IMAGE="${A30_IMAGE:-a30-toolchain:latest}"
JOBS="${A30_JOBS:-$(nproc)}"
CONFIGURE_ONLY=0

if [[ "${1:-}" == "--configure-only" ]]; then
    CONFIGURE_ONLY=1
fi

command -v docker >/dev/null 2>&1 || { echo "docker not found" >&2; exit 2; }
docker image inspect "${IMAGE}" >/dev/null 2>&1 || {
    echo "missing Docker image '${IMAGE}'; see port/miyooa30/README.md" >&2
    exit 2
}

mkdir -p "${BUILD_DIR}"

echo "DoomRPG Miyoo A30 build"
echo "  image:  ${IMAGE}"
echo "  source: ${SRC_DIR} -> /src"
echo "  build:  ${BUILD_DIR} -> /builddir"
echo "  jobs:   ${JOBS}"

docker run --rm \
    -v "${SRC_DIR}:/src" \
    -v "${BUILD_DIR}:/builddir" \
    -e "A30_JOBS=${JOBS}" \
    -e "A30_CONFIGURE_ONLY=${CONFIGURE_ONLY}" \
    "${IMAGE}" \
    bash -lc '
        set -euo pipefail

        # The source tree is bind-mounted from the host, so its owner UID does
        # not match root inside the container.
        git config --global --add safe.directory /src

        cmake -S /src -B /builddir -G Ninja \
            -DCMAKE_TOOLCHAIN_FILE=/src/port/miyooa30/toolchain-a30.cmake \
            -DCMAKE_BUILD_TYPE=Release \
            -DMIYOO_A30=ON

        if [[ "${A30_CONFIGURE_ONLY}" == "1" ]]; then
            exit 0
        fi

        cmake --build /builddir -j"${A30_JOBS}"

        src=/builddir/src/doomrpg
        if [[ ! -f "${src}" ]]; then
            src=/builddir/doomrpg
        fi
        arm-linux-gnueabihf-strip -o /builddir/doomrpg.stripped "${src}"
        cp /builddir/doomrpg.stripped /builddir/doomrpg
    '

if [[ "${CONFIGURE_ONLY}" == "1" ]]; then
    exit 0
fi

# Docker owns the bind-mounted build tree; hand it back to the caller.
docker run --rm -v "${BUILD_DIR}:/builddir" "${IMAGE}" \
    chown -R "$(id -u):$(id -g)" /builddir >/dev/null

echo "built ${BUILD_DIR}/doomrpg"
