#include "AppController.h"
#include "collect/SystemCollector.h"
#include "collect/ProcessCollector.h"
#include "ui/ConsoleRenderer.h"

#include <windows.h>
#include <conio.h>
#include <algorithm>
#include <unordered_map>
#include <chrono>
#include <thread>
#include <cstdio>

using namespace std::chrono_literals;

namespace core {

struct AppController::Snapshot {
    collect::SystemTimes sys_times;
    std::vector<collect::RawProcess> procs;
};

static void enableVT()
{
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;
    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode)) return;
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, mode);
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    if (hIn != INVALID_HANDLE_VALUE) {
        DWORD imode = 0;
        if (GetConsoleMode(hIn, &imode)) {
            imode &= ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT);
            SetConsoleMode(hIn, imode);
        }
    }
}

AppController::AppController(const Config& cfg) : cfg_(cfg) {
    enableVT();
}

static int getConsoleSize(int& w, int& h) {
    CONSOLE_SCREEN_BUFFER_INFO info{};
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleScreenBufferInfo(hOut, &info)) {
        w = info.srWindow.Right - info.srWindow.Left + 1;
        h = info.srWindow.Bottom - info.srWindow.Top + 1;
        return 0;
    }
    return -1;
}

int AppController::run() {
    ui::ConsoleRenderer renderer;
    collect::SystemCollector sysc;
    collect::ProcessCollector proc;

    // initial snapshot for deltas
    auto prev_sys = sysc.read_times();
    auto prev_list = proc.snapshot();

    // map pid->time
    for (auto& p : prev_list) prev_proc_time_[p.pid] = p.total_time_100ns;

    while (running_) {
        tick();

        // compute sizes, render
        getConsoleSize(console_width_, console_height_);
        renderer.render(sys_, procs_, selected_index_, scroll_offset_, console_width_, console_height_);

        handleInput();
        std::this_thread::sleep_for(std::chrono::milliseconds(cfg_.refresh_ms));
    }

    // show cursor before exit
    printf("\x1b[?25h");
    return 0;
}

void AppController::tick() {
    collect::SystemCollector sysc;
    collect::ProcessCollector proc;

    auto sys_prev = collect::SystemTimes{ prev_sys_idle_, prev_sys_kernel_, prev_sys_user_ };
    auto sys_now = sysc.read_times();

    // system CPU percent
    uint64_t idle_d = sys_now.idle - sys_prev.idle;
    uint64_t ker_d = sys_now.kernel - sys_prev.kernel;
    uint64_t usr_d = sys_now.user - sys_prev.user;
    uint64_t total_d = ker_d + usr_d;
    double cpu_total = 0.0;
    if (total_d > 0 && total_d > idle_d) cpu_total = (double)(total_d - idle_d) * 100.0 / (double)total_d;

    // memory
    MEMORYSTATUSEX st{}; st.dwLength = sizeof(st);
    GlobalMemoryStatusEx(&st);

    sys_.cpu_total_pct = cpu_total;
    sys_.mem_total = st.ullTotalPhys;
    sys_.mem_used = st.ullTotalPhys - st.ullAvailPhys;

    // processes
    auto list_now = proc.snapshot();

    // build vector with CPU%
    std::vector<ProcessInfo> out;
    out.reserve(list_now.size());

    for (auto& r : list_now) {
        uint64_t prev = 0;
        auto it = prev_proc_time_.find(r.pid);
        if (it != prev_proc_time_.end()) prev = it->second;
        uint64_t pdelta = (r.total_time_100ns >= prev) ? (r.total_time_100ns - prev) : 0ULL;
        double cpu_pct = 0.0;
        if (total_d > 0) cpu_pct = (double)pdelta * 100.0 / (double)total_d;
        ProcessInfo pi;
        pi.pid = r.pid;
        pi.name = r.name;
        pi.cpu_pct = cpu_pct;
        pi.working_set = r.working_set;
        pi.cpu_time_100ns = r.total_time_100ns;
        out.push_back(std::move(pi));
    }

    // update prev maps and system times
    prev_sys_idle_ = sys_now.idle;
    prev_sys_kernel_ = sys_now.kernel;
    prev_sys_user_ = sys_now.user;
    prev_proc_time_.clear();
    for (auto& r : list_now) prev_proc_time_[r.pid] = r.total_time_100ns;

    // sort
    auto cmp = [&](const ProcessInfo& a, const ProcessInfo& b){
        switch (cfg_.sort_key) {
            case SortKey::CPU: return cfg_.ascending ? (a.cpu_pct < b.cpu_pct) : (a.cpu_pct > b.cpu_pct);
            case SortKey::MEM: return cfg_.ascending ? (a.working_set < b.working_set) : (a.working_set > b.working_set);
            case SortKey::NAME: return cfg_.ascending ? (a.name < b.name) : (a.name > b.name);
            case SortKey::PID: default: return cfg_.ascending ? (a.pid < b.pid) : (a.pid > b.pid);
        }
    };
    std::sort(out.begin(), out.end(), cmp);

    procs_.swap(out);

    // clamp selection
    if (selected_index_ >= (int)procs_.size()) selected_index_ = (int)procs_.size() - 1;
    if (selected_index_ < 0) selected_index_ = 0;
}

static bool tryTerminate(uint32_t pid) {
    HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (!h) return false;
    BOOL ok = TerminateProcess(h, 1);
    CloseHandle(h);
    return ok == TRUE;
}

void AppController::handleInput() {
    while (_kbhit()) {
        int ch = _getch();
        if (ch == 0 || ch == 224) { // arrows
            int ch2 = _getch();
            if (ch2 == 72) { // up
                if (selected_index_ > 0) selected_index_--;
            } else if (ch2 == 80) { // down
                if (selected_index_ + 1 < (int)procs_.size()) selected_index_++;
            }
            continue;
        }
        if (ch == 'q' || ch == 'Q') { running_ = false; return; }
        if (ch == 'c' || ch == 'C') { cfg_.sort_key = SortKey::CPU; cfg_.ascending = !cfg_.ascending; }
        if (ch == 'm' || ch == 'M') { cfg_.sort_key = SortKey::MEM; cfg_.ascending = !cfg_.ascending; }
        if (ch == 'n' || ch == 'N') { cfg_.sort_key = SortKey::NAME; cfg_.ascending = !cfg_.ascending; }
        if (ch == 'p' || ch == 'P') { cfg_.sort_key = SortKey::PID; cfg_.ascending = !cfg_.ascending; }
        if (ch == 'k' || ch == 'K') {
            if (selected_index_ >= 0 && selected_index_ < (int)procs_.size()) {
                uint32_t pid = procs_[selected_index_].pid;
                printf("\x1b[s\x1b[0m\nConfirm kill PID %u? (y/N) ", pid);
                int ans = _getch();
                printf("\x1b[u"); // restore
                if (ans == 'y' || ans == 'Y') {
                    tryTerminate(pid);
                }
            }
        }
    }
}

} // namespace core
