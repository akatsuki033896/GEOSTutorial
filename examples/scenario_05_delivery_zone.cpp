// 阶段 5：4326 下约 500m 等效 buffer（度）+ 与 zone_admin 交；Charles St 简化
#include <iostream>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>

#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_05_delivery_zone\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    // TODO: kStoreCharles buffer(~0.00449°) ∩ kZoneAdmin
    // TODO: DouglasPeuckerSimplifier 简化 kCharlesSt
    (void)reader;

    return 0;
}