//
// npu_monitor.cpp — RK3562 NPU 监控实现
// 通过 debugfs / devfreq 读取 NPU 利用率、频率和功耗
//

#include "npu_monitor.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <dirent.h>
#include <cerrno>
#include <unistd.h>

// RK3562 NPU 常见路径
static const char* NPU_LOAD_PATHS[] = {
    "/sys/kernel/debug/rknpu/load",          // Rockchip NPU debugfs (RK3562)
    "/sys/class/devfreq/ffbc0000.npu/load",  // devfreq sysfs
    "/sys/devices/platform/ffbc0000.npu/devfreq/ffbc0000.npu/load",
    nullptr
};

static const char* NPU_FREQ_PATHS[] = {
    "/sys/class/devfreq/ffbc0000.npu/cur_freq",
    "/sys/devices/platform/ffbc0000.npu/devfreq/ffbc0000.npu/cur_freq",
    nullptr
};

// 尝试读取 int 值，成功返回 true
static bool try_read_int(const char* path, long long* out) {
    FILE* fp = fopen(path, "r");
    if (!fp) return false;
    int r = fscanf(fp, "%lld", out);
    fclose(fp);
    return r == 1;
}

// 尝试读取文件首字符为百分比值（如 "45\n" 表示 45%）
static bool try_read_load_pct(const char* path, float* out) {
    FILE* fp = fopen(path, "r");
    if (!fp) return false;

    char buf[64];
    if (!fgets(buf, sizeof(buf), fp)) {
        fclose(fp);
        return false;
    }
    fclose(fp);

    // Rockchip NPU debugfs load 格式: "0%", "45%", "100%"
    // 或其他格式: 直接数字
    char* end = nullptr;
    long val = strtol(buf, &end, 10);
    if (end > buf) {
        if (*end == '%') {
            *out = (float)val;
            return true;
        }
        *out = (float)val;
        return true;
    }
    return false;
}

NpuInfo get_npu_info() {
    NpuInfo info;
    info.load_pct = -1.0f;
    info.freq_mhz = -1;
    info.power_mw = -1.0f;
    info.available = false;

    // 先检查 debugfs 是否已挂载
    if (access("/sys/kernel/debug", F_OK) != 0) {
        // debugfs 未挂载，尝试通过 devfreq 路径
    }

    // 1. 读取 NPU 利用率
    for (int i = 0; NPU_LOAD_PATHS[i] != nullptr; i++) {
        if (try_read_load_pct(NPU_LOAD_PATHS[i], &info.load_pct)) {
            info.available = true;
            break;
        }
    }

    // 2. 读取 NPU 频率
    for (int i = 0; NPU_FREQ_PATHS[i] != nullptr; i++) {
        long long freq_hz = 0;
        if (try_read_int(NPU_FREQ_PATHS[i], &freq_hz)) {
            info.freq_mhz = freq_hz / 1000000; // Hz → MHz
            info.available = true;
            break;
        }
    }

    // 3. NPU 功耗（部分内核版本支持）
    // 调试路径: /sys/kernel/debug/rknpu/power 或通过 devfreq trans_stat 推算
    // 暂时返回 -1，后续按实际内核版本补充

    return info;
}

bool npu_is_available() {
    NpuInfo info = get_npu_info();
    return info.available;
}
