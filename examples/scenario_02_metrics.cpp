// 阶段 2：门店到 Charles Street 距离、POI 凸包
#include <iostream>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>
#include <geos/io/WKTWriter.h>
#include <memory>
#include <vector>

#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_02_metrics\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    // TODO: 三点凸包 vs kZoneAdmin 面积比
    (void)reader;

    auto geom_storeCharles = reader.read(boston::kStoreCharles.data());
    auto geom_storeTremont = reader.read(boston::kStoreTremont.data());
    auto geom_charlesSt = reader.read(boston::kCharlesSt.data());

    // 获取 kStoreTremont 到 kCharlesSt距离
    double dis_charles = geom_storeCharles->distance(geom_charlesSt.get());
    double dis_tremont = geom_storeTremont->distance(geom_charlesSt.get());
    std::cout << "From Charles store to Charles St.:" << dis_charles << '\n';
    std::cout << "From tremont store to Charles St.:" << dis_tremont << '\n';

    // kStoreTremont, kStoreCharles, kCharlesSt凸包

    // 创建地理对象集合
    std::vector<std::unique_ptr<geos::geom::Geometry>> geoms;
    geoms.push_back(std::move(geom_charlesSt));
    geoms.push_back(std::move(geom_storeCharles));
    geoms.push_back(std::move(geom_storeTremont));

    auto collect = factory->createGeometryCollection(std::move(geoms));

    auto convex = collect->convexHull();

    geos::io::WKTWriter writer;
    std::string output = writer.write(convex.get());
    // 和通过 union 得到的地理集合求凸包结果相同，但 union 开销大很多
    std::cout << output << '\n';

    // 比较面积
    auto geom_zone = reader.read(boston::kZoneAdmin.data());
    double area_zone = geom_zone->getArea();
    double area_convex = convex->getArea();
    std::cout << "area_zone: " << area_zone << '\n';
    std::cout << "area_convex: " << area_convex << '\n'; 
    return 0;
}