#!/bin/bash
# build.sh — 边缘节点性能监控交叉编译脚本
# 用法:
#   ./build.sh                  # 本地编译（x86_64 测试用）
#   ./build.sh cross            # RK3562 aarch64 交叉编译
#   ./build.sh cross /path/to/toolchain/bin/  # 指定工具链路径

set -e

BUILD_DIR="build"
CROSS_MODE=0
TOOLCHAIN_PREFIX=""

if [ "$1" = "cross" ]; then
    CROSS_MODE=1
    BUILD_DIR="build-rk3562"
    TOOLCHAIN_PREFIX="${2:-aarch64-linux-gnu-}"
fi

echo "=== edge-monitor 编译脚本 ==="

# 创建构建目录
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

if [ $CROSS_MODE -eq 1 ]; then
    echo "[*] 交叉编译目标: RK3562 (aarch64, Cortex-A53)"
    echo "[*] 工具链前缀: ${TOOLCHAIN_PREFIX}"
    cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_TOOLCHAIN_FILE=../toolchain/aarch64-linux-gnu.cmake \
        -DCROSS_PREFIX="${TOOLCHAIN_PREFIX}"
else
    echo "[*] 本地编译 (x86_64, 用于功能测试)"
    cmake .. -DCMAKE_BUILD_TYPE=Release
fi

cmake --build . -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

echo ""
echo "=== 编译完成 ==="
file edge-monitor 2>/dev/null || true
ls -lh edge-monitor 2>/dev/null || true
