//
// perf_monitor.h — 边缘节点资源监控核心接口
// 纯 C 接口，跨平台（Linux / Android / Buildroot / Ubuntu）
//

#ifndef EDGE_MONITOR_PERF_MONITOR_H
#define EDGE_MONITOR_PERF_MONITOR_H

#include <cstdint>

// 获取 CPU 使用率（百分比，第一次调用返回 0.0）
float get_cpu_usage();

// 获取全系统 PSS 内存占用（所有进程合计，单位 MB）
float get_memory_pss();

// 获取全系统 USS 内存占用（所有进程合计，单位 MB）
float get_memory_uss();

// 获取电池温度（单位 °C，返回 -1.0 表示读取失败）
float get_battery_temp();

// 获取 SoC（系统级芯片）温度（单位 °C，返回 -1.0 表示读取失败）
float get_soc_temp();

// 获取 CPU 核心数量
int get_cpu_core_count();

// 获取指定 CPU 核心当前频率（单位 MHz，返回 -1 表示读取失败）
long long get_cur_frequency(int core);

// 获取系统总内存（单位 MB）
long long get_total_memory();

// 获取系统可用内存（单位 MB）
long long get_available_memory();

#endif // EDGE_MONITOR_PERF_MONITOR_H
