//
// main.cpp — 边缘节点性能监控 CLI 入口
// 用法:
//   ./edge-monitor                  # 每秒输出 JSON 到 stdout
//   ./edge-monitor --once           # 单次采集
//   ./edge-monitor --interval 5     # 每 5 秒采集
//   ./edge-monitor --no-npu         # 跳过 NPU 采集
//

#include "perf_monitor.h"
#include "npu_monitor.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <signal.h>

static volatile bool running = true;

static void sig_handler(int) { running = false; }

// 简易 JSON 输出（不引入第三方库，手写格式化）
static void print_metrics_json(bool with_npu) {
    float cpu = get_cpu_usage();
    float pss = get_memory_pss();
    float uss = get_memory_uss();
    float bat_temp = get_battery_temp();
    float soc_temp = get_soc_temp();
    long long total_mem = get_total_memory();
    long long avail_mem = get_available_memory();
    int core_count = get_cpu_core_count();

    // 时间戳（ISO 8601 简化格式）
    time_t now = time(nullptr);
    struct tm* tm = localtime(&now);
    char time_buf[32];
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%dT%H:%M:%S", tm);

    printf("{");
    printf("\"ts\":\"%s\"", time_buf);
    printf(",\"cpu\":%.1f", cpu);
    printf(",\"mem_pss_mb\":%.1f", pss);
    printf(",\"mem_uss_mb\":%.1f", uss);
    printf(",\"mem_total_mb\":%lld", total_mem);
    printf(",\"mem_avail_mb\":%lld", avail_mem);
    printf(",\"temp_bat\":%.1f", bat_temp);
    printf(",\"temp_soc\":%.1f", soc_temp);

    printf(",\"cpu_freq\":[");
    for (int i = 0; i < core_count; i++) {
        if (i > 0) printf(",");
        printf("%lld", get_cur_frequency(i));
    }
    printf("]");

    if (with_npu) {
        NpuInfo npu = get_npu_info();
        if (npu.available) {
            printf(",\"npu_load\":%.1f", npu.load_pct);
            printf(",\"npu_freq_mhz\":%lld", npu.freq_mhz);
            if (npu.power_mw >= 0) {
                printf(",\"npu_power_mw\":%.1f", npu.power_mw);
            }
        }
    }

    printf("}\n");
    fflush(stdout);
}

static void print_usage(const char* prog) {
    fprintf(stderr,
        "edge-monitor — 边缘节点性能监控 v1.0\n"
        "用法: %s [选项]\n"
        "选项:\n"
        "  --once          单次采集后退出\n"
        "  --interval N    采集间隔秒数（默认 1 秒）\n"
        "  --no-npu        跳过 NPU 采集\n"
        "  --help          显示此帮助\n",
        prog);
}

int main(int argc, char* argv[]) {
    bool once = false;
    bool with_npu = true;
    int interval = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--once") == 0) {
            once = true;
        } else if (strcmp(argv[i], "--no-npu") == 0) {
            with_npu = false;
        } else if (strcmp(argv[i], "--interval") == 0 && i + 1 < argc) {
            interval = atoi(argv[++i]);
            if (interval < 1) interval = 1;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "未知选项: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    // 第一次调用 CPU 使用率返回 0，预热一次
    get_cpu_usage();

    if (once) {
        sleep(1); // 等 1 秒让 CPU diff 有效
        print_metrics_json(with_npu);
        return 0;
    }

    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);

    while (running) {
        print_metrics_json(with_npu);
        sleep(interval);
    }

    return 0;
}
