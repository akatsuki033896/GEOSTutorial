// 阶段 7：C API 计算 MaintZone 争议面积（与阶段 4 数值一致）
#include <iostream>

#include <geos_c.h>

#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_07_c_api\n";

    // TODO: initGEOS → WKTReader → GEOSIntersection → GEOSArea
    // TODO: 使用 boston::kMaintZoneA / kMaintZoneB（转为 const char*）
    (void)boston::kMaintZoneA;

    return 0;
}