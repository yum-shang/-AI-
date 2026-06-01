//
// Created by 33583 on 2026/5/31.
//

#ifndef PURE_CPP_PERF_MONITOR_PERF_MONITOR_H
#define PURE_CPP_PERF_MONITOR_PERF_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

// 获取 CPU 使用率（百分比，第一次调用返回 0.0）
float getCpuUsage();

// 获取 PSS 内存占用（单位 MB）
float getMemoryPss();

// 获取 USS 内存占用 = Private_Clean + Private_Dirty（单位 MB）
float getMemoryUss();

// 获取电池温度（单位 °C，返回 -1.0 表示读取失败）
float getBatteryTemp();

// 获取 SoC（系统级芯片）温度（单位 °C，返回 -1.0 表示读取失败）
float getSocTemp();

// 获取当前 CPU 核心频率（单位 kHz，返回 -1 表示读取失败）
long long getCurFrequency(int core);

#ifdef __cplusplus
}
#endif

#endif //PURE_CPP_PERF_MONITOR_PERF_MONITOR_H
