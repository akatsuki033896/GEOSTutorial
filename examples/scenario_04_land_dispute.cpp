// 阶段 4：MaintZone overlay 全套（intersection / difference / union / symDifference）
#include <iostream>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>
#include <geos/geom/Geometry.h>

#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_04_land_dispute\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    // TODO: kMaintZoneA、B — intersection、双向 difference、Union、symDifference、面积校验
    (void)reader;
    auto geom_zone_a = reader.read(boston::kMaintZoneA.data());
    auto geom_zone_b = reader.read(boston::kMaintZoneB.data());

    geos::geom::Geometry* gp_a = geom_zone_a.get();
    geos::geom::Geometry* gp_b = geom_zone_b.get();
    auto intersects = geom_zone_a->intersection(gp_b);
    auto diff  = geom_zone_a->difference(gp_b);
    auto uni = geom_zone_a->Union(gp_b);
    auto sym_diff = geom_zone_a->symDifference(gp_b);

    double area_union = uni->getArea();
    double area_calc = geom_zone_a->getArea() + geom_zone_b->getArea() - diff->getArea();

    std::cout << "union: " << area_union << '\n';
    std::cout << "A + B + difference: " << area_calc << '\n';
    return 0;
}