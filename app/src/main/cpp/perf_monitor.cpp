//
// Created by 33583 on 2026/5/31.
//
#include "perf_monitor.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <strings.h>
#include <unistd.h>
#include <dirent.h>
#include <mutex>

// ==================== CPU 采集部分 ====================
static long long last_total_cpu = 0;
static long long last_all_proc_cpu = 0;
static std::mutex cpu_mutex;

static long long read_total_cpu_time() {
    FILE* fp = fopen("/proc/stat", "r");
    if (!fp) return 0;
    char line[256];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);

    unsigned long long user, nice, system, idle, iowait, irq, softirq;
    if (sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu",
               &user, &nice, &system, &idle, &iowait, &irq, &softirq) >= 4) {
        return (long long)(user + nice + system + idle + iowait + irq + softirq);
    }
    return 0;
}

static long long read_all_processes_cpu_time() {
    DIR* dir = opendir("/proc");
    if (!dir) return 0;

    long long total = 0;
    struct dirent* entry;

    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_type != DT_DIR) continue;// 只处理目录（android DNK）

        const char* name = entry->d_name;
        if (name[0] < '0' || name[0] > '9') continue;

        char path[256];
        snprintf(path, sizeof(path), "/proc/%s/stat", name);

        FILE* fp = fopen(path, "r");
        if (!fp) continue;

        char line[1024];
        if (!fgets(line, sizeof(line), fp)) {
            fclose(fp);
            continue;
        }
        fclose(fp);

        char* p = strrchr(line, ')');
        if (!p) continue;
        p++;

        char* saveptr;
        char* token = strtok_r(p, " ", &saveptr);
        for (int i = 0; i < 11 && token; i++) {
            token = strtok_r(nullptr, " ", &saveptr);
        }
        if (!token) continue;
        long long utime = atoll(token);

        token = strtok_r(nullptr, " ", &saveptr);
        if (!token) continue;
        long long stime = atoll(token);

        total += utime + stime;
    }

    closedir(dir);
    return total;
}

float getCpuUsage() {
    std::lock_guard<std::mutex> lock(cpu_mutex);
    long long total_cpu = read_total_cpu_time();
    long long all_proc_cpu = read_all_processes_cpu_time();
    if (total_cpu <= 0 || all_proc_cpu <= 0) return 0.0f;

    float usage = 0.0f;
    if (last_total_cpu > 0 && last_all_proc_cpu > 0) {
        long long total_diff = total_cpu - last_total_cpu;
        long long proc_diff = all_proc_cpu - last_all_proc_cpu;
        if (total_diff > 0) {
            usage = (proc_diff * 100.0f) / total_diff;
        }
    }
    last_total_cpu = total_cpu;
    last_all_proc_cpu = all_proc_cpu;
    return usage;
}

// ==================== 内存 PSS 采集部分（纯 C++） ====================
// 扫描 /proc 下所有进程，累加每个进程的 Pss，返回 KB
static long long read_total_pss() {
    DIR* dir = opendir("/proc");
    if (!dir) return 0;

    long long total_pss_kb = 0;
    struct dirent* entry;

    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_type != DT_DIR) continue;
        const char* name = entry->d_name;
        if (name[0] < '0' || name[0] > '9') continue;

        char path[256];
        snprintf(path, sizeof(path), "/proc/%s/smaps", name);
        FILE* fp = fopen(path, "r");
        if (!fp) continue;

        char line[512];
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "Pss:", 4) == 0) {
                char* p = line + 4;
                while (*p == ' ' || *p == '\t') p++;
                total_pss_kb += atoll(p);
            }
        }
        fclose(fp);
    }
    closedir(dir);
    return total_pss_kb;
}

float getMemoryPss() {
    long long pss_kb = read_total_pss();
    if (pss_kb <= 0) return 0.0f;
    return pss_kb / 1024.0f;
}

// ==================== 内存 USS 采集部分 ====================
// USS = Private_Clean + Private_Dirty（纯私有内存）
static long long read_total_uss() {
    DIR* dir = opendir("/proc");
    if (!dir) return 0;

    long long total_uss_kb = 0;
    struct dirent* entry;

    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_type != DT_DIR) continue;
        const char* name = entry->d_name;
        if (name[0] < '0' || name[0] > '9') continue;

        char path[256];
        snprintf(path, sizeof(path), "/proc/%s/smaps", name);
        FILE* fp = fopen(path, "r");
        if (!fp) continue;

        char line[512];
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "Private_Clean:", 14) == 0) {
                char* p = line + 14;
                while (*p == ' ' || *p == '\t') p++;
                total_uss_kb += atoll(p);
            } else if (strncmp(line, "Private_Dirty:", 14) == 0) {
                char* p = line + 14;
                while (*p == ' ' || *p == '\t') p++;
                total_uss_kb += atoll(p);
            }
        }
        fclose(fp);
    }
    closedir(dir);
    return total_uss_kb;
}

float getMemoryUss() {
    long long uss_kb = read_total_uss();
    if (uss_kb <= 0) return 0.0f;
    return uss_kb / 1024.0f;
}

// ==================== 温度采集部分 ====================
// 扫描指定路径下所有 thermal_zone 子目录，读取 type 和 temp 文件，
// 筛选出 type 内容中包含 keyword 的传感器，对其温度值累加并统计个数。
// base_path : 扫描的基路径，如 /sys/class/thermal
// keyword  : 匹配关键字（大小写不敏感），如 "cpu"、"bat"
// out_sum  : [输出] 所有匹配传感器的温度总和（单位 °C）
// 返回值   : 匹配到的传感器个数；调用方用 out_sum / 返回值 得到平均温度
static int scan_thermal_zones_by_keyword(const char* base_path, const char* keyword, float* out_sum) {
    DIR* dir = opendir(base_path);
    if (!dir) return 0;

    int count = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        // 只处理目录项（/sys 下每个 thermal_zoneN 都是目录）
        if (entry->d_type != DT_DIR) continue;
        // 只处理以 thermal_zone 开头的目录
        if (strncmp(entry->d_name, "thermal_zone", 12) != 0) continue;

        // --- 读取传感器的 type 文件 ---
        // type 文件内容是一行字符串，如 "cpu-thermal"、"battery-thermal"、"ddr-thermal"
        char type_path[256];
        snprintf(type_path, sizeof(type_path),
                 "%s/%s/type", base_path, entry->d_name);

        FILE* fp_type = fopen(type_path, "r");
        if (!fp_type) continue;
        char type_buf[64];
        if (!fgets(type_buf, sizeof(type_buf), fp_type)) {
            fclose(fp_type);
            continue;
        }
        fclose(fp_type);

        // 去掉末尾换行符
        type_buf[strcspn(type_buf, "\n")] = '\0';

        // --- 判断 type 是否包含关键字（大小写不敏感） ---
        // 在 type 字符串中逐位置匹配 keyword[0]，匹配上后再用 strncasecmp 完整比较
        bool matched = false;
        for (int i = 0; type_buf[i]; i++) {
            if (tolower((unsigned char)type_buf[i]) == keyword[0] &&
                strncasecmp(&type_buf[i], keyword, strlen(keyword)) == 0) {
                matched = true;
                break;
            }
        }
        // 不匹配则跳过这个传感器
        if (!matched) continue;

        // --- 读取匹配到的传感器的 temp 文件 ---
        // temp 文件内容为毫摄氏度值（整数），如 "35000" 表示 35.000°C
        char temp_path[256];
        snprintf(temp_path, sizeof(temp_path),
                 "%s/%s/temp", base_path, entry->d_name);

        FILE* fp_temp = fopen(temp_path, "r");
        if (!fp_temp) continue;
        char temp_buf[32];
        if (!fgets(temp_buf, sizeof(temp_buf), fp_temp)) {
            fclose(fp_temp);
            continue;
        }
        fclose(fp_temp);

        // 将毫摄氏度转成摄氏度并累加
        long millideg = atol(temp_buf);
        *out_sum += millideg / 1000.0f;
        count++;
    }

    closedir(dir);
    // 返回匹配到的传感器个数，用于后续算平均
    return count;
}

// 根据关键字获取平均温度。
// 优先扫描 /sys/class/thermal，如果没找到再扫描 /sys/devices/virtual/thermal 作为回退。
// 两个路径都找不到则返回 -1.0，表示读取失败（-1 不是合法的温度值，便于与 0°C 区分）。
static float get_temp_by_keyword(const char* keyword) {
    float temp_sum = 0.0f;
    int count = scan_thermal_zones_by_keyword("/sys/class/thermal", keyword, &temp_sum);
    if (count == 0) {
        count = scan_thermal_zones_by_keyword("/sys/devices/virtual/thermal", keyword, &temp_sum);
    }
    if (count == 0) return -1.0f;
    // 多个同类型传感器取平均（如多个 CPU 核心的温度传感器）
    return temp_sum / count;
}

// 返回电池温度（°C），匹配 type 中包含 "bat" 的传感器（如 "battery-thermal"）
float getBatteryTemp() {
    return get_temp_by_keyword("bat");
}

// 返回 SoC（系统级芯片）温度（°C），匹配 type 中包含 "soc" 的传感器（如 "soc-thermal"）。
// RK3562 等开发板上 CPU、GPU 等核心设备温度统一记为 SoC 温度。
float getSocTemp() {
    return get_temp_by_keyword("soc");
}

//==================== 查看cpu频率 ====================
// 返回指定核心的当前频率，单位 MHz；读取失败返回 -1
long long getCurFrequency(int core) {
    // 从系统动态获取 CPU 核心数量
    int cpu_count = sysconf(_SC_NPROCESSORS_CONF);
    if (core < 0 || core >= cpu_count) return -1;

    char path[256];
    snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq", core);
    FILE* fp = fopen(path, "r");
    if (!fp) return -1;

    long long freq_khz = 0;
    if (fscanf(fp, "%lld", &freq_khz) != 1) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    // 转成 MHz 返回
    return freq_khz / 1000;
}