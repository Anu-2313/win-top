#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace collect {

struct RawProcess {
    uint32_t pid = 0;
    std::wstring name;
    uint64_t total_time_100ns = 0; // kernel+user
    size_t working_set = 0; // bytes
};

class ProcessCollector {
public:
    std::vector<RawProcess> snapshot();
};

} // namespace collect
