// 阶段 2：门店到 Charles Street 距离、POI 凸包
#include <iostream>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>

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

    auto geom_zone = reader.read(boston::kZoneAdmin.data());
    double area_zone = geom_zone->getArea();
    
    return 0;
}