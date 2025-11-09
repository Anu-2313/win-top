#pragma once
#include <cstdint>
#include <windows.h>

namespace collect {

struct SystemTimes {
    uint64_t idle = 0;    // 100ns units
    uint64_t kernel = 0;  // includes idle
    uint64_t user = 0;
};

class SystemCollector {
public:
    SystemTimes read_times();
};

} // namespace collect
