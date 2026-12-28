// 阶段 5：4326 下约 500m 等效 buffer（度）+ 与 zone_admin 交；Charles St 简化
#include <iostream>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>
#include <geos/operation/buffer/BufferOp.h>

#include "scenario_wkt.hpp"

using geos::operation::buffer::BufferOp;

int main() {
    std::cout << "scenario_05_delivery_zone\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    (void)reader;

    // TODO: kStoreCharles buffer(~0.00449°) ∩ kZoneAdmin
    auto geom_store = reader.read(boston::kStoreCharles.data());
    auto geom_admin = reader.read(boston::kZoneAdmin.data());

    // 纬度方向约 500m 对应 ≈0.0045° 做 buffer
    double buf_deg = 0.00449;
    auto buffer = BufferOp::bufferOp(geom_store.get(), buf_deg);

    // TODO: DouglasPeuckerSimplifier 简化 kCharlesSt

    return 0;
}