#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include <unordered_map>

namespace core {

enum class SortKey { CPU, MEM, NAME, PID };

struct Config {
    int refresh_ms = 1000;
    SortKey sort_key = SortKey::CPU;
    bool ascending = false;
};

struct ProcessInfo {
    uint32_t pid = 0;
    std::wstring name;
    double cpu_pct = 0.0;
    size_t working_set = 0;
    // internal tracking fields (not rendered)
    uint64_t cpu_time_100ns = 0; // kernel+user in 100ns
};

struct SystemStats {
    double cpu_total_pct = 0.0;
    uint64_t mem_total = 0; // bytes
    uint64_t mem_used = 0;  // bytes
};

class AppController {
public:
    AppController(const Config& cfg);
    int run();

private:
    struct Snapshot;
    void tick();
    void handleInput();

    Config cfg_;
    SystemStats sys_{};
    std::vector<ProcessInfo> procs_;

    // selection
    int selected_index_ = 0;
    int scroll_offset_ = 0;

    // previous for CPU deltas
    uint64_t prev_sys_idle_ = 0;
    uint64_t prev_sys_kernel_ = 0;
    uint64_t prev_sys_user_ = 0;
    // per-process previous times by pid
    std::unordered_map<uint32_t, uint64_t> prev_proc_time_;

    // console size
    int console_width_ = 120;
    int console_height_ = 30;
    bool running_ = true;
};

} // namespace core
