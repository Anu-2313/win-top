#include "core/AppController.h"
#include <cstdio>

int main() {
    core::Config cfg;
    cfg.refresh_ms = 1000;
    cfg.sort_key = core::SortKey::CPU;
    cfg.ascending = false;

    core::AppController app(cfg);
    return app.run();
}
