#include <iostream>
#include <string>

#include <geos_c.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>
#include <geos/io/WKTWriter.h>

#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_00_bootstrap\n";
    std::cout << "GEOS " << GEOSversion() << "\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    // TODO: 读取 boston::kMaintZoneA / kMaintZoneB，输出 intersection 面积与 WKT
    auto geom_a = reader.read(boston::kMaintZoneA.data());
    auto geom_b = reader.read(boston::kMaintZoneB.data());

    auto geom_int = geom_a->intersection(geom_b.get());

    geos::io::WKTWriter writer;
    auto inter_wkt = writer.write(geom_int.get());
    std::cout << inter_wkt << '\n';
    return 0;
}