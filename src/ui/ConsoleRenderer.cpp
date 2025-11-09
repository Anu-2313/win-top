#include "ConsoleRenderer.h"
#include <windows.h>
#include <cstdio>
#include <string>
#include <algorithm>

static std::string narrow(const std::wstring& ws) {
    if (ws.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    std::string s(needed, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), s.data(), needed, nullptr, nullptr);
    return s;
}

static std::string humanBytes(uint64_t b) {
    static const char* units[] = {"B","KiB","MiB","GiB","TiB"};
    int u = 0; double d = (double)b;
    while (d >= 1024.0 && u < 4) { d /= 1024.0; ++u; }
    char buf[64]; snprintf(buf, sizeof(buf), "%.1f %s", d, units[u]);
    return buf;
}

namespace ui {

void ConsoleRenderer::render(const core::SystemStats& sys,
                             const std::vector<core::ProcessInfo>& procs,
                             int selected_index,
                             int& scroll_offset,
                             int width, int height) {
    // hide cursor, clear
    printf("\x1b[?25l\x1b[H\x1b[0m");

    // Header
    printf("win-top  CPU: %5.1f%%   MEM: %s / %s\r\n",
           sys.cpu_total_pct,
           humanBytes(sys.mem_used).c_str(),
           humanBytes(sys.mem_total).c_str());

    // Columns
    printf(" PID      CPU%%   MEM        NAME\r\n");

    int rows = height - 4; // header + cols + footer lines
    if (rows < 1) rows = 1;
    int n = (int)procs.size();

    if (selected_index < scroll_offset) scroll_offset = selected_index;
    if (selected_index >= scroll_offset + rows) scroll_offset = selected_index - rows + 1;
    if (scroll_offset < 0) scroll_offset = 0;

    int end = std::min(n, scroll_offset + rows);
    for (int i = scroll_offset; i < end; ++i) {
        const auto& p = procs[i];
        bool sel = (i == selected_index);
        std::string name = narrow(p.name);
        if ((int)name.size() > width - 32) name.resize(std::max(0, width - 32));
        if (sel) printf("\x1b[7m");
        printf(" %6u  %6.2f  %9s  %s\r\n", p.pid, p.cpu_pct, humanBytes(p.working_set).c_str(), name.c_str());
        if (sel) printf("\x1b[0m");
    }

    // Footer
    printf("\x1b[0m[c]CPU [m]Mem [n]Name [p]PID  [k]Kill  [q]Quit\r\n");
}

} // namespace ui
