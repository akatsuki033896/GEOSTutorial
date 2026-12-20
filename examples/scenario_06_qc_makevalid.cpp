// 阶段 6：kParcelDirty isValid / makeValid 前后面积
#include <iostream>

#include <geos/geom/GeometryFactory.h>
#include <geos/io/WKTReader.h>

#include "scenario_wkt.hpp"

int main() {
    std::cout << "scenario_06_qc_makevalid\n";

    auto factory = geos::geom::GeometryFactory::create();
    geos::io::WKTReader reader(*factory);

    // TODO: 读取 kParcelDirty，检查 isValid，修复后对比面积与顶点数
    (void)reader;

    return 0;
}