#!/bin/bash

# Build script for DE-Datalogger using Docker
# This script builds the project in a Docker container with the proper OpenWRT toolchain

set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
PROJECT_DIR="$SCRIPT_DIR"

echo "======================================"
echo "DE-Datalogger Docker Build Script"
echo "======================================"
echo ""

# Check if Docker is installed
if ! command -v docker &> /dev/null; then
    echo "❌ Error: Docker is not installed or not in PATH"
    echo "Please install Docker Desktop from: https://www.docker.com/products/docker-desktop"
    exit 1
fi

echo "✅ Docker found: $(docker --version)"
echo ""

# Build Docker image
echo "📦 Building Docker image with OpenWRT toolchain..."
docker build -t de-datalogger-builder:latest "$PROJECT_DIR"

if [ $? -ne 0 ]; then
    echo "❌ Failed to build Docker image"
    exit 1
fi

echo ""
echo "✅ Docker image built successfully"
echo ""

# Run compilation in Docker container
echo "🔨 Starting compilation in Docker container..."
echo ""

# Build with ROOT_TEST_DEPLOY so pending data uses /root/DEDatalogger_test on Omega (optional)
CFLAGS_EXTRA="${CFLAGS_EXTRA:--DROOT_TEST_DEPLOY}"
export CFLAGS_EXTRA

docker run --rm \
    -v "$PROJECT_DIR:/project" \
    -w /project \
    -e STAGING_DIR=/toolchain/openwrt-sdk/staging_dir \
    -e CFLAGS_EXTRA="$CFLAGS_EXTRA" \
    de-datalogger-builder:latest \
    /bin/bash -c "
        echo '=== Setting up environment ===' && \
        export TOOLCHAIN_ROOT=/toolchain/openwrt-sdk && \
        export STAGING_DIR=/toolchain/openwrt-sdk/staging_dir && \
        export PATH=/toolchain/openwrt-sdk/staging_dir/toolchain-mipsel_24kc_gcc-7.5.0_musl/bin:/usr/bin:/usr/local/bin:\$PATH && \
        export CC=mipsel-openwrt-linux-gcc && \
        echo 'Toolchain: \$TOOLCHAIN_ROOT' && \
        echo 'Compiler: ' && which mipsel-openwrt-linux-gcc && \
        mipsel-openwrt-linux-gcc --version | head -1 && \
        echo '' && \
        echo '=== Starting build (Makefile) ===' && \
        make clean && \
        make all CFLAGS_EXTRA=\"\$CFLAGS_EXTRA\" && \
        echo '' && \
        echo '=== Build complete ===' && \
        ls -lh DEDatalogger/Debug/DEDatalogger 2>/dev/null || ls -lh build/bin/ 2>/dev/null || true
    "

if [ $? -eq 0 ]; then
    echo ""
    echo "======================================"
    echo "✅ Build completed successfully!"
    echo "======================================"
    echo ""
    echo "📦 Build outputs:"
    echo "   Binary: DEDatalogger/Debug/DEDatalogger"
    echo ""
    echo "📤 Deploy to Omega for testing (root directory):"
    echo "   ./deploy/build_and_deploy_to_omega.sh <OMEGA_IP>"
    echo "   or: OMEGA_IP=192.168.1.100 ./deploy/build_and_deploy_to_omega.sh"
    echo ""
else
    echo ""
    echo "======================================"
    echo "❌ Build failed"
    echo "======================================"
    echo ""
    echo "Check the error messages above for details."
    exit 1
fi
