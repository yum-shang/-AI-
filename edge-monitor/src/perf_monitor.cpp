//
// perf_monitor.cpp — 边缘节点资源监控核心实现
// 通过 /proc 和 /sys 文件系统零拷贝读取系统性能数据
// 编译: g++ -std=c++11 -pthread
//
#include "perf_monitor.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <unistd.h>
#include <dirent.h>
#include <mutex>
#include <strings.h>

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
        if (entry->d_type != DT_DIR) continue;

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

float get_cpu_usage() {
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

// ==================== 内存 PSS 采集部分 ====================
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

float get_memory_pss() {
    long long pss_kb = read_total_pss();
    if (pss_kb <= 0) return 0.0f;
    return pss_kb / 1024.0f;
}

// ==================== 内存 USS 采集部分 ====================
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

float get_memory_uss() {
    long long uss_kb = read_total_uss();
    if (uss_kb <= 0) return 0.0f;
    return uss_kb / 1024.0f;
}

// ==================== 系统内存信息 ====================
long long get_total_memory() {
    FILE* fp = fopen("/proc/meminfo", "r");
    if (!fp) return -1;

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "MemTotal:", 9) == 0) {
            long long kb = 0;
            sscanf(line + 9, "%lld", &kb);
            fclose(fp);
            return kb / 1024; // MB
        }
    }
    fclose(fp);
    return -1;
}

long long get_available_memory() {
    FILE* fp = fopen("/proc/meminfo", "r");
    if (!fp) return -1;

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "MemAvailable:", 13) == 0) {
            long long kb = 0;
            sscanf(line + 13, "%lld", &kb);
            fclose(fp);
            return kb / 1024; // MB
        }
    }
    fclose(fp);
    return -1;
}

// ==================== 温度采集部分 ====================
static int scan_thermal_zones(const char* base_path, const char* keyword, float* out_sum) {
    DIR* dir = opendir(base_path);
    if (!dir) return 0;

    int count = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_type != DT_DIR) continue;
        if (strncmp(entry->d_name, "thermal_zone", 12) != 0) continue;

        char type_path[256];
        snprintf(type_path, sizeof(type_path), "%s/%s/type", base_path, entry->d_name);

        FILE* fp_type = fopen(type_path, "r");
        if (!fp_type) continue;
        char type_buf[64];
        if (!fgets(type_buf, sizeof(type_buf), fp_type)) {
            fclose(fp_type);
            continue;
        }
        fclose(fp_type);

        type_buf[strcspn(type_buf, "\n")] = '\0';

        bool matched = false;
        for (int i = 0; type_buf[i]; i++) {
            if (tolower((unsigned char)type_buf[i]) == keyword[0] &&
                strncasecmp(&type_buf[i], keyword, strlen(keyword)) == 0) {
                matched = true;
                break;
            }
        }
        if (!matched) continue;

        char temp_path[256];
        snprintf(temp_path, sizeof(temp_path), "%s/%s/temp", base_path, entry->d_name);

        FILE* fp_temp = fopen(temp_path, "r");
        if (!fp_temp) continue;
        char temp_buf[32];
        if (!fgets(temp_buf, sizeof(temp_buf), fp_temp)) {
            fclose(fp_temp);
            continue;
        }
        fclose(fp_temp);

        long millideg = atol(temp_buf);
        *out_sum += millideg / 1000.0f;
        count++;
    }
    closedir(dir);
    return count;
}

static float get_temp_by_keyword(const char* keyword) {
    float temp_sum = 0.0f;
    int count = scan_thermal_zones("/sys/class/thermal", keyword, &temp_sum);
    if (count == 0) {
        count = scan_thermal_zones("/sys/devices/virtual/thermal", keyword, &temp_sum);
    }
    if (count == 0) return -1.0f;
    return temp_sum / count;
}

float get_battery_temp() {
    return get_temp_by_keyword("bat");
}

float get_soc_temp() {
    return get_temp_by_keyword("soc");
}

// ==================== CPU 频率采集 ====================
int get_cpu_core_count() {
    long n = sysconf(_SC_NPROCESSORS_CONF);
    return n > 0 ? (int)n : 0;
}

long long get_cur_frequency(int core) {
    int cpu_count = get_cpu_core_count();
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
    return freq_khz / 1000; // kHz → MHz
}
