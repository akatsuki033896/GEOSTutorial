// 阶段 9：GEOS 源码 OverlayNG 阅读作业（无业务几何必填）
#include <iostream>

#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_09_read_source\n";
    std::cout << "Homework: clone libgeos/geos, browse tests/unit/operation/overlay/\n";
    std::cout << "Homework: ctest -R overlay (in GEOS build tree)\n";
    std::cout << "MaintZoneA WKT (for your gtest notes):\n" << boston::kMaintZoneA << "\n";

    return 0;
}