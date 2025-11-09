#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include "core/AppController.h"

namespace ui {

class ConsoleRenderer {
public:
    void render(const core::SystemStats& sys,
                const std::vector<core::ProcessInfo>& procs,
                int selected_index,
                int& scroll_offset,
                int width, int height);
};

} // namespace ui
