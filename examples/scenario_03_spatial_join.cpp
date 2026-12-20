// 阶段 3：Frog Pond within Common、PreparedGeometry 批量 intersects、DE-9IM
#include <iostream>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>

#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_03_spatial_join\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    // TODO: kFrogPond 与 kBostonCommon — within / contains
    // TODO: Garden 做 Prepared，网格点 intersects 计时
    // TODO: relate() 输出 DE-9IM
    (void)reader;

    return 0;
}