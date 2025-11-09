#include "SystemCollector.h"

namespace collect {

static uint64_t to100ns(const FILETIME& ft) {
    ULARGE_INTEGER ui{}; ui.LowPart = ft.dwLowDateTime; ui.HighPart = ft.dwHighDateTime; return ui.QuadPart; }

SystemTimes SystemCollector::read_times() {
    FILETIME idle, kernel, user;
    SystemTimes t{};
    if (GetSystemTimes(&idle, &kernel, &user)) {
        t.idle = to100ns(idle);
        t.kernel = to100ns(kernel);
        t.user = to100ns(user);
    }
    return t;
}

} // namespace collect
