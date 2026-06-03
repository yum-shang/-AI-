//
// npu_monitor.h — RK3562 NPU 监控接口
//

#ifndef EDGE_MONITOR_NPU_MONITOR_H
#define EDGE_MONITOR_NPU_MONITOR_H

// NPU 信息结构体
struct NpuInfo {
    float load_pct;       // NPU 利用率百分比（0.0~100.0，-1 表示读取失败）
    long long freq_mhz;   // NPU 当前频率 MHz（-1 表示读取失败）
    float power_mw;       // NPU 功耗 mW（-1 表示读取失败）
    bool available;       // NPU 是否可用
};

// 获取 NPU 状态快照
NpuInfo get_npu_info();

// 检查 NPU 驱动是否可用（debugfs 挂载、设备节点存在等）
bool npu_is_available();

#endif // EDGE_MONITOR_NPU_MONITOR_H
