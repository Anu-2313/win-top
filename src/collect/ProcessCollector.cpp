#include "ProcessCollector.h"

#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <vector>

namespace collect {

static uint64_t to100ns(const FILETIME& ft) {
    ULARGE_INTEGER ui{}; ui.LowPart = ft.dwLowDateTime; ui.HighPart = ft.dwHighDateTime; return ui.QuadPart; }

std::vector<RawProcess> ProcessCollector::snapshot() {
    std::vector<RawProcess> out;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return out;

    PROCESSENTRY32W pe{}; pe.dwSize = sizeof(pe);
    if (!Process32FirstW(snap, &pe)) { CloseHandle(snap); return out; }

    do {
        RawProcess rp{};
        rp.pid = pe.th32ProcessID;
        rp.name = pe.szExeFile;

        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, rp.pid);
        if (h) {
            FILETIME ct, et, kt, ut;
            if (GetProcessTimes(h, &ct, &et, &kt, &ut)) {
                rp.total_time_100ns = to100ns(kt) + to100ns(ut);
            }
            PROCESS_MEMORY_COUNTERS pmc{};
            if (GetProcessMemoryInfo(h, &pmc, sizeof(pmc))) {
                rp.working_set = pmc.WorkingSetSize;
            }
            CloseHandle(h);
        }

        out.push_back(std::move(rp));
    } while (Process32NextW(snap, &pe));

    CloseHandle(snap);
    return out;
}

} // namespace collect
