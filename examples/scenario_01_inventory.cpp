// 阶段 1：WKT/WKB 清单、Public Garden 带洞多边形
#include <iostream>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>
#include <geos/io/WKBWriter.h>
#include <memory>
#include <sstream>
#include <utility>
#include <vector>

#include "scenario_wkt.hpp"

using namespace geos::geom;

int main() {
    std::cout << "scenario_01_inventory\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    (void)reader;
    auto geom_common = reader.read(boston::kBostonCommon.data());
    auto geom_garden = reader.read(boston::kPublicGardenShell.data());
    // 获取外环
    std::unique_ptr<geos::geom::CoordinateSequence> coords = geom_garden->getCoordinates();
    auto ring_outer = factory->createLinearRing(*coords);

    // 获取kLagoonHole坐标序列
    auto geom_hole = reader.read(boston::kLagoonHole.data());
    coords = geom_hole->getCoordinates();

    // 构造内环
    auto ring_inner = factory->createLinearRing(*coords);
    
    // 构造新多边形
    std::vector<std::unique_ptr<LinearRing>> holes;
    holes.push_back(std::move(ring_inner));
    auto polygon = factory->createPolygon(std::move(ring_outer), std::move(holes));
    
    // auto polygon = geom_garden->difference(geom_hole.get());
    // std::cout << *(polygon->getCoordinates()) << '\n';

    geos::io::WKBWriter writer;

    // 输出WKB
    // std::ostringstream oss(std::ios::binary);
    // writer.write(*polygon, oss);
    // std::cout << oss.str() << '\n';

    // 输出WKB hex
    std::ostringstream hex_oss;
    writer.writeHEX(*polygon, hex_oss);
    // std::cout << hex_oss.str() << '\n';
    
    double area_common = geom_common->getArea();
    double area_garden = geom_garden->getArea();
    double area_poly = polygon->getArea();

    std::cout << "area_common: " << area_common << '\n';
    std::cout << "area_garden: " << area_garden << '\n';
    std::cout << "area_polygon: " << area_poly << '\n';
    return 0;
}