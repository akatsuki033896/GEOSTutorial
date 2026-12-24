// 阶段 3：Frog Pond within Common、PreparedGeometry 批量 intersects
#include <chrono>
#include <iostream>
#include <cstddef>
#include <vector>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>
#include <geos/geom/prep/PreparedGeometryFactory.h>
#include <geos/geom/IntersectionMatrix.h>
#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_03_spatial_join\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    auto geom_frogpond = reader.read(boston::kFrogPond.data());
    auto geom_boston = reader.read(boston::kBostonCommon.data());
    // 点 frogpond 是否在 boston 内
    if (geom_frogpond->within(geom_boston.get())) {
        std::cout << "FrogPond is in Boston." << '\n';
    }
    if (geom_boston->contains(geom_frogpond.get())) {
        std::cout << "FrogPond is in Boston." << '\n';
    }

    auto geom_garden = reader.read(boston::kPublicGardenShell.data());

    // 获取 garden 的包围盒
    auto bbox = geom_garden->getEnvelopeInternal();
    double const min_x = bbox->getMinX();
    double const min_y = bbox->getMinY();
    double const max_x = bbox->getMaxX();
    double const max_y = bbox->getMaxY();

    auto prepared_garden = geos::geom::prep::PreparedGeometryFactory::prepare(geom_garden.get());
    // 收集网格点
    std::vector<geos::geom::Coordinate> grid_points;
    double const step_x = 0.0001;
    double const step_y = 0.0001;
    for (double i = min_x; i <= max_x; i += step_x) {
        for (double j = min_y; j <= max_y; j += step_y) {
            grid_points.emplace_back(i, j);
        }
    }

    // PreparedGeometry 和 Geometry 性能比较
    using clock = std::chrono::steady_clock;
    using ms = std::chrono::duration<double, std::milli>;
    // PreparedGeometry 耗时
    std::size_t hits_prepared = 0;
    auto const t_prepared_0 = clock::now();
    for (auto const& coord : grid_points) {
        auto pt = factory->createPoint(coord);
        if (prepared_garden->intersects(pt.get())) {
            ++hits_prepared;
        }
    }
    auto const t_prepared_1 = clock::now();
    double const prepared_ms = ms(t_prepared_1 - t_prepared_0).count();
    // Geometry 耗时
    std::size_t hits_naive = 0;
    auto const t_naive_0 = clock::now();
    for (auto const& coord : grid_points) {
        auto pt = factory->createPoint(coord);
        if (geom_garden->intersects(pt.get())) {
            ++hits_naive;
        }
    }
    auto const t_naive_1 = clock::now();
    double const naive_ms = ms(t_naive_1 - t_naive_0).count();

    std::cout << "grid_n=" << grid_points.size() << '\n'; // 1794
    std::cout << "hits_prepared=" << hits_prepared << " prepared_ms=" << prepared_ms << '\n'; // 1.0493ms
    std::cout << "hits_naive=" << hits_naive << " naive_ms=" << naive_ms << '\n'; // 5.1908ms

    // 输出DE-9IM
    auto geom_charlesSt = reader.read(boston::kCharlesSt.data());
    auto matrix = geom_charlesSt->relate(geom_frogpond.get());
    std::cout << "DE-9IM=" << matrix.get()->toString() << '\n'; // DE-9IM=FF1FF00F2
    return 0;
}