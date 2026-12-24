# GEOS 情景教程：波士顿 Common 片区开放空间分析

> 配套文档：[GEOS Learning.md](./GEOS%20Learning.md)（理论路径与知识点）；本文是同一仓库的**情景化实操**，九节与 Learning 九个阶段一一对应。  
> **真实地点**：美国马萨诸塞州波士顿（Boston）**Boston Common（波士顿公共绿地）** 与 **Public Garden（公共花园）** 一带。  
> **数据坐标系**：**EPSG:4326（WGS84）**，顺序为 `经度 纬度`**（**`x y`**）**，与 PostGIS、`ST_GeomFromText`、主流 **WKT Playground** 一致，复制即用可在地图上定位。

---

## 为什么选这里

| 理由 | 说明 |
|------|------|
| 真实存在 | 美国最古老城市公园之一，OpenStreetMap / 卫星图上可辨认 |
| 公开数据 | [Analyze Boston - Open Space](https://data.boston.gov/dataset/open-space) 含 `shape_wkt`；可经 ArcGIS REST 按需导出 GeoJSON |
| Playground 友好 | 几何落在波士顿城区，缩放级别约 **15–16** 即可看清 |

**推荐在线验证（任选其一）**：

- [OpenStreetMap WKT Playground](https://clydedacruz.github.io/openstreetmap-wkt-playground/) — 粘贴 WKT → Plot Shape  
- [Spatial-Sandbox WKT Viewer](https://spatialsandbox.app/pages/wkt-viewer) — 侧边栏选 **EPSG:4326**  
- [wktmap.com](https://wktmap.com/) — 支持标注 EPSG

**数据再现行**（与本教程简化几何时同源）：

```http
GET https://gis.boston.gov/arcgis/rest/services/BaseServices/Open_Space_Public/FeatureServer/0/query?where=SITE_NAME%20IN%20('Boston%20Common','Public%20Garden')&outSR=4326&outFields=SITE_NAME,ACRES&f=geojson
```

官方登记面积（英亩）：Boston Common **≈45.74**，Public Garden **≈23.51**（属性字段 `ACRES`）。

---

## 情景设定

对 **Common / Garden 走廊** 做矢量分析：开放空间边界、查尔斯街（Charles Street）零售服务范围、与维护标段重叠争议、以及普查脏图斑修复。全流程用 **GEOS C++** 实现。

| 数据集 ID | 现实对应 | 角色 |
|-----------|----------|------|
| `zone_admin` | 分析区外包矩形（两园外扩约 800m） | 裁剪与报表范围 |
| `boston_common` | 官方边界简化（14 顶点） | 面要素 |
| `public_garden` | 官方边界简化 + ** lagoon 内环（洞）** | 带洞面 |
| `parcel_maint_a/b` | **教学用** 叠置维护标段（沿 Charles Street 真实廊道） | 争议叠加 |
| `charles_st` | Charles Street 中心线简化 | 线要素 |
| `store_charles`, `store_tremont` | Charles St / Tremont St 侧商业点 | 配送 POI |
| `frog_pond` | Boston Common 内 Frog Pond 代表点 | 空间筛选 |
| `parcel_dirty` | 自交多边形（坐标仍在 Common 北侧） | 质控 |

> **重要**：在 EPSG:4326 下，`getArea()` 单位是**平方度**，不能直接当平方米。阶段 1–7 以 **Playground 可视 + 拓扑正确** 为主；阶段 8 用 **EPSG:26986（Massachusetts State Plane）** 做米制面积与英亩对照。

下面九节与 [GEOS Learning.md](./GEOS%20Learning.md) 九个阶段同名对应；每节均给出入口文件、实现步骤与 API 表。

---

## 工程约定

```text
examples/scenario_00_bootstrap.cpp … scenario_09_read_source.cpp
data/scenario_wkt.hpp    # 本章 WKT 常量
```

构建（仓库根目录）：

```bash
cmake -B build -G Ninja && cmake --build build
./build/scenario_00_bootstrap
```

目标列表见根目录 `CMakeLists.txt` 中的 `SCENARIO_TARGETS`。

Windows 可使用 `cmake --preset windows-osgeo4w` 与 README 中的 build preset；与 macOS 命令不同，但 scenario 目标一致。

---

## 如何使用本教程

每个阶段按下面顺序推进，缺一步容易导致下一节对不上数据或 API。

1. 读本节「学习目标」与 [GEOS Learning.md](./GEOS%20Learning.md) 中对应阶段的知识点。
2. 打开 `examples/scenario_XX_*.cpp`，对照「实现步骤」填空或改写 `TODO`。
3. 用「主要 API」表核对是否包含所需头文件；API 名称以本机 GEOS 头文件与 [Doxygen](https://libgeos.org/doxygen/) 为准。
4. 编译运行，对照「建议日志」；几何形状用下方 Playground WKT 目视检查。
5. 勾选「过关」清单，再进入下一阶段。

**谓词与叠加不要混用**：返回 `bool` 的 `intersects`、`within` 等属于**空间关系**；返回新几何的 `intersection`、`union` 等属于 **Overlay 叠加**（Learning 阶段 4）。

---

## 通用代码约定（各 scenario 共用）

下列模式在阶段 0–7 中反复出现；先建工厂与 reader，再读取 `data/scenario_wkt.hpp` 中的常量。

| 步骤 | API / 类型 | 头文件 |
|------|------------|--------|
| 创建工厂 | `geos::geom::GeometryFactory::create()` | `<geos/geom/GeometryFactory.h>` |
| 读 WKT | `geos::io::WKTReader reader(*factory)` → `reader.read(ptr)` | `<geos/io/WKTReader.h>` |
| 写出 WKT | `geos::io::WKTWriter::write(geom)` | `<geos/io/WKTWriter.h>` |
| 几何所有权 | `read` 返回 `std::unique_ptr<Geometry>`；传给其他 API 时常用 `.get()` | — |
| 版本号（C API） | `GEOSversion()` | `<geos_c.h>` |

```cpp
auto factory = geos::geom::GeometryFactory::create();
geos::io::WKTReader reader(*factory);
auto geom = reader.read(boston::kBostonCommon.data()); // string_view → const char*
```

学习阶段建议在 `main` 外层 `try/catch (geos::util::GEOSException const& e)` 打印 `e.what()`，便于区分 WKT 错误与拓扑错误（Learning「常见坑」）。

---

## Playground 一键预览包

将下面整段粘贴到 [WKT Playground](https://clydedacruz.github.io/openstreetmap-wkt-playground/) 文本框（可多几何谓词分开贴；或逐条贴）：

**分析区** `zone_admin`

```text
POLYGON((-71.07304219453758 42.351333054950764, -71.06134246568134 42.351333054950764, -71.06134246568134 42.358407902108674, -71.07304219453758 42.358407902108674, -71.07304219453758 42.351333054950764))
```

**Boston Common（简化官方边界）**

```text
POLYGON((-71.06325725536335 42.35760757262334, -71.06388888901724 42.357405494664945, -71.06913215992273 42.35616759020948, -71.0691882100508 42.35610234546001, -71.0691800878502 42.35602415989712, -71.06720198387688 42.352654434954324, -71.06533426443862 42.35323144284731, -71.06468794599243 42.35248349992045, -71.06464986565767 42.3525102609778, -71.06342569255938 42.35523472114811, -71.06214255780593 42.35652200276427, -71.0621688797359 42.356592371589606, -71.06323462912194 42.357603854022486, -71.06325725536335 42.35760757262334))
```

**Public Garden（外环简化；阶段 1 在代码里加 lagoon 洞）**

```text
POLYGON((-71.07066074956491 42.35213305495076, -71.06774856956591 42.35273825885994, -71.06772893653141 42.35277489804512, -71.06773208098618 42.35281191094256, -71.06948580072466 42.35595898033782, -71.0695232854611 42.35598175576643, -71.06956293479062 42.35599271216561, -71.06960087378914 42.35599368512866, -71.07218583286108 42.35541628330898, -71.07221136541939 42.355406256321885, -71.07223116390759 42.35539119878293, -71.07224153144854 42.35536871477495, -71.0722406176303 42.35534552889099, -71.07066074956491 42.35213305495076))
```

**Charles Street**

```text
LINESTRING(-71.07075 42.35220, -71.07055 42.35450, -71.07035 42.35680)
```

**POI（点）**

```text
POINT(-71.07028 42.35472)
POINT(-71.06380 42.35390)
POINT(-71.06590 42.35510)
```

---

### `data/scenario_wkt.hpp`（与 Playground 一致）

```cpp
#pragma once
#include <string_view>

namespace boston {

inline constexpr std::string_view kZoneAdmin =
    "POLYGON((-71.07304219453758 42.351333054950764, -71.06134246568134 42.351333054950764, "
    "-71.06134246568134 42.358407902108674, -71.07304219453758 42.358407902108674, "
    "-71.07304219453758 42.351333054950764))";

inline constexpr std::string_view kBostonCommon =
    "POLYGON((-71.06325725536335 42.35760757262334, -71.06388888901724 42.357405494664945, "
    "-71.06913215992273 42.35616759020948, -71.0691882100508 42.35610234546001, "
    "-71.0691800878502 42.35602415989712, -71.06720198387688 42.352654434954324, "
    "-71.06533426443862 42.35323144284731, -71.06468794599243 42.35248349992045, "
    "-71.06464986565767 42.3525102609778, -71.06342569255938 42.35523472114811, "
    "-71.06214255780593 42.35652200276427, -71.0621688797359 42.356592371589606, "
    "-71.06323462912194 42.357603854022486, -71.06325725536335 42.35760757262334))";

inline constexpr std::string_view kPublicGardenShell =
    "POLYGON((-71.07066074956491 42.35213305495076, -71.06774856956591 42.35273825885994, "
    "-71.06772893653141 42.35277489804512, -71.06773208098618 42.35281191094256, "
    "-71.06948580072466 42.35595898033782, -71.0695232854611 42.35598175576643, "
    "-71.06956293479062 42.35599271216561, -71.06960087378914 42.35599368512866, "
    "-71.07218583286108 42.35541628330898, -71.07221136541939 42.355406256321885, "
    "-71.07223116390759 42.35539119878293, -71.07224153144854 42.35536871477495, "
    "-71.0722406176303 42.35534552889099, -71.07066074956491 42.35213305495076))";

// Public Garden 内湖 Lagoon（教学近似洞，坐标在真实湖面范围内）
inline constexpr std::string_view kLagoonHole =
    "POLYGON((-71.07105 42.35355, -71.06955 42.35355, -71.06955 42.35455, "
    "-71.07105 42.35455, -71.07105 42.35355))";

// 维护标段重叠（沿 Charles Street 廊道，教学简化 — 非官方地块）
inline constexpr std::string_view kMaintZoneA =
    "POLYGON((-71.0718 42.3530, -71.0685 42.3530, -71.0685 42.3565, "
    "-71.0718 42.3565, -71.0718 42.3530))";
inline constexpr std::string_view kMaintZoneB =
    "POLYGON((-71.0705 42.3535, -71.0672 42.3535, -71.0672 42.3570, "
    "-71.0705 42.3570, -71.0705 42.3535))";

inline constexpr std::string_view kCharlesSt =
    "LINESTRING(-71.07075 42.35220, -71.07055 42.35450, -71.07035 42.35680)";

inline constexpr std::string_view kStoreCharles = "POINT(-71.07028 42.35472)";
inline constexpr std::string_view kStoreTremont = "POINT(-71.06380 42.35390)";
inline constexpr std::string_view kFrogPond = "POINT(-71.06590 42.35510)";

inline constexpr std::string_view kParcelDirty =
    "POLYGON((-71.0645 42.3570, -71.0630 42.3582, -71.0615 42.3570, "
    "-71.0630 42.3578, -71.0645 42.3570))";

} // namespace boston
```

---

## 阶段 0 · 入职验收：版本 + 维护标段相交烟测

**入口文件**：`examples/scenario_00_bootstrap.cpp`  
**对应 Learning**：阶段 0（环境与调试）

### 学习目标

确认本机构建与 GEOS 版本可用；用 WKT 读入两片教学多边形，完成一次 **Overlay 求交** 并输出结果，作为后续阶段 4 的数值锚点。

### 情景

入职首日先跑通 **WGS84 WKT** 管线，再用沿 Charles Street 廊道的 **MaintZoneA / MaintZoneB** 计算叠置争议区域（教学层，非官方面要素）。

### 实现步骤

1. 根目录配置并编译，运行 `./build/scenario_00_bootstrap`（或 Windows 下 `build\Release\scenario_00_bootstrap.exe`）。
2. 在 `main` 开头调用 `GEOSversion()` 并打印。
3. 用 `WKTReader::read` 读取 `boston::kMaintZoneA`、`boston::kMaintZoneB`。
4. 调用 `geom_a->intersection(geom_b.get())`，对结果调用 `getArea()`（可选）并用 `WKTWriter::write` 输出 WKT。
5. 在 Playground 分别粘贴 A、B 与交集多边形，确认叠置位置在 Charles Street 西侧。

### 主要 API 与头文件

| API | 头文件 | 本阶段用途 |
|-----|--------|------------|
| `GEOSversion()` | `<geos_c.h>` | 打印链接的 GEOS 版本 |
| `WKTReader::read` | `<geos/io/WKTReader.h>` | 从常量 WKT 得到 `Geometry` |
| `Geometry::intersection` | `<geos/geom/Geometry.h>`（经 reader 间接包含） | 两片面的叠置交集 |
| `Geometry::getArea` | 同上 | 交集面积（平方度） |
| `WKTWriter::write` | `<geos/io/WKTWriter.h>` | 将交集写出为 WKT |

### 建议日志

至少包含两行语义明确的输出，例如版本行与交集 WKT；若打印面积，单位注明为「平方度」。

### 期望（约）

- 争议区域为矩形叠置：`intersection` 的 `getArea()` ≈ **6×10⁻⁶ 平方度**（宽约 0.002° × 高约 0.003°）。  
- Playground 上可见小块重叠面；调试器中单步进入 `intersection` 时，返回几何类型一般为 `Polygon`。

### 过关

- [ ] 能说明 `WKTReader` 为何需要 `GeometryFactory` 的引用或指针。  
- [ ] 已成功运行 `scenario_00_bootstrap` 并核对交集 WKT。  
- [ ] （可选）在调试器中观察 `intersection` 返回类型为 `Polygon`。

---

## 阶段 1 · 开放空间入库：WKT/WKB 清单

**入口文件**：`examples/scenario_01_inventory.cpp`  
**对应 Learning**：阶段 1（几何模型与 IO）

### 学习目标

不只会 `read(WKT)`，还要能用工厂 **构造带洞多边形**，并完成 WKB 往返与面积核对。

### 情景

Analyze Boston 开放空间数据入库：Common 与 Public Garden 边界进清单；Garden 需在代码中补上 **Lagoon 内环（洞）**，实心外环与带洞版本面积应可区分。

### 实现步骤

| 步骤 | 做什么 | 建议 API |
|------|--------|----------|
| INV-1 | 读入 `kBostonCommon`、`kPublicGardenShell` | `WKTReader::read` |
| INV-2 | 从 Garden 外环与 `kLagoonHole` 构造 `Polygon` | `getCoordinates()` → `createLinearRing`；`createPolygon(外环, 内环列表)` |
| INV-3 | 对 Common、实心 Garden、带洞 Garden 各做 WKB 写出再读回，比较 `getArea()` | `WKBWriter::write`、`WKBReader::read` |
| INV-4 | 输出 CSV 行：`name, area_deg2, wkb_bytes`（字节数为 WKB 缓冲区长度） | `getArea()`、`ostringstream` 等 |

带洞多边形也可尝试 `geom_garden->difference(geom_hole)` 作对照，但过关要求以「外环 + 内环」构造为准（与 Learning 练习一致）。

### 主要 API 与头文件

| API | 头文件 | 本阶段用途 |
|-----|--------|------------|
| `GeometryFactory::createLinearRing` | `<geos/geom/GeometryFactory.h>` | 外环 / 内环 |
| `GeometryFactory::createPolygon` | 同上 | 组装带洞面 |
| `Geometry::getCoordinates` | `<geos/geom/Geometry.h>` | 从已有面取环坐标 |
| `WKBWriter` / `WKBReader` | `<geos/io/WKBWriter.h>`、`<geos/io/WKBReader.h>` | 二进制往返 |
| `Geometry::getArea` | 同上 | 清单中的 `area_deg2` |

### Playground

仅外环 Garden 与带洞 `POLYGON((外环...), (洞...))` 对比，确认湖面区域被镂空。

### 过关

- [ ] `scenario_01_inventory` 输出三行：Common、Garden 实心、Garden 带洞。  
- [ ] 带洞版 `getArea()` **严格小于** 实心版；WKB 往返后面积相对误差 < 1e−9。  
- [ ] 能说明 `Geometry` 为何以 `unique_ptr` 传递（Learning 阶段 1 过关项）。

---

## 阶段 2 · 指标：谁离 Charles Street 更近

**入口文件**：`examples/scenario_02_metrics.cpp`  
**对应 Learning**：阶段 2（度量与基本变换）

### 学习目标

会用 **距离** 与 **凸包** 做简单空间指标；明确本教程在 EPSG:4326 下距离单位为**度**，不是米。

### 情景

配送分析：Charles St 店与 Tremont St 店谁更靠近 **Charles Street** 中心线；三家要素（两店 + 街道线）的凸包相对分析区 `kZoneAdmin` 占多大比例。

### 实现步骤

1. `read` 得到 `kStoreCharles`、`kStoreTremont`、`kCharlesSt`。
2. 分别计算 `geom_store->distance(geom_line.get())`（或 `DistanceOp`），比较两距离，打印 `nearest=Charles|Tremont` 与较小者的 `distance_deg=...`。
3. 将三点（或两店 + 线）放入 `GeometryCollection`，对其 `convexHull()`；读取 `kZoneAdmin` 面积。
4. 输出 `hull_area_deg2 / zone_area_deg2` 比例（保留若干有效数字）。

### 主要 API 与头文件

| API | 头文件 | 本阶段用途 |
|-----|--------|------------|
| `Geometry::distance` | `<geos/geom/Geometry.h>` | 点到线最短距离（度） |
| `DistanceOp`（可选） | `<geos/operation/distance/DistanceOp.h>` | 需要最近点坐标时使用 |
| `GeometryFactory::createGeometryCollection` | `<geos/geom/GeometryFactory.h>` | 合并多个几何再算凸包 |
| `Geometry::convexHull` | `<geos/geom/Geometry.h>` | 凸包多边形 |
| `Geometry::getArea` | 同上 | 凸包与分析区面积比 |

### 建议日志

```text
nearest=Charles
distance_deg=...
hull_ratio=...
```

### Playground

同时显示 `kCharlesSt` 与两店，目测更近者为 Charles St 侧门店。

### 过关

- [ ] 输出 `nearest=Charles|Tremont` 与 `distance_deg=...`。  
- [ ] 输出凸包相对 `kZoneAdmin` 的面积比。  
- [ ] 能说明该距离是欧氏距离而非沿路网距离（Learning 阶段 2）。

---

## 阶段 3 · 空间筛选：Frog Pond 与 Garden 网格谓词

**入口文件**：`examples/scenario_03_spatial_join.cpp`  
**对应 Learning**：阶段 3（空间关系与 DE-9IM）

### 学习目标

区分 **拓扑谓词**（`within`、`intersects`）与 **Overlay**（`intersection`）；会用 `PreparedGeometry` 对**大量点**重复判断相交，并对比耗时。

### 情景

活动许可组查询 **Frog Pond** 是否在 **Boston Common** 内；城市规划组在分析区上布 **网格候选点**，批量判断哪些点与 **Public Garden** 相交（模拟「空间连接」初版）。

### 实现步骤

**步骤 A — 点是否在 Common 内**

1. `read`：`kFrogPond`（点）、`kBostonCommon`（面）。
2. 调用 `geom_frog->within(geom_common.get())`；对照调用 `geom_common->contains(geom_frog.get())`。
3. 两谓词在此情景下应同时为真；日志各写一句或合并为一句，避免重复刷屏。

**步骤 B — 生成网格点（不在此步做谓词筛选）**

1. `read`：`kPublicGardenShell`（本阶段可用实心外环；带洞 Garden 为进阶对照）。
2. 用 `geom->getEnvelopeInternal()` 取 min/max 经度、纬度。
3. 在信封范围内按步长（如 `0.0001°`）双层循环，将 `(x,y)` 存入 `std::vector<Coordinate>`。可选：改用 `kZoneAdmin` 信封以增大点数。
4. 用 `GeometryFactory::createPoint(coord)` 造点几何时，循环内每次新建即可（勿在步骤 B 里调用 `contains` 预筛网格）。

**步骤 C — Prepared 批量 `intersects` 与计时**

1. `PreparedGeometryFactory::prepare(geom_garden.get())` **放在循环外**，只 prepare 一次。
2. 对全部网格点：`prepared->intersects(pt.get())`，统计 `hits_prepared`。
3. 用 `std::chrono::steady_clock` 只包住谓词循环，打印 `prepared_ms=...`（浮点毫秒）。
4. 第二趟对同一批点调用 `geom_garden->intersects(pt.get())`，统计 `hits_naive`，打印 `naive_ms=...`。
5. 检查 `hits_prepared == hits_naive`；打印 `grid_n=...`。

**步骤 D — DE-9IM（Learning 知识点，可后补）**

1. `read`：`kCharlesSt`（线）。
2. `geom_frog->relate(geom_charles.get())` 得到九交矩阵字符串；日志一行 `DE-9IM=...`。
3. 若尚未学习 DE-9IM，可先留 `TODO`，但过关清单对应项保持未勾选。

### 主要 API 与头文件

| API | 头文件 | 本阶段用途 |
|-----|--------|------------|
| `Geometry::within` / `contains` | `<geos/geom/Geometry.h>` | 点–面包含关系 |
| `Geometry::getEnvelopeInternal` | 同上 | 网格范围 |
| `GeometryFactory::createPoint` | `<geos/geom/GeometryFactory.h>` | 网格点几何 |
| `PreparedGeometryFactory::prepare` | `<geos/geom/prep/PreparedGeometryFactory.h>` | 预处理面要素 |
| `PreparedGeometry::intersects` | `<geos/geom/prep/PreparedGeometry.h>` | 批量加速相交判断 |
| `Geometry::intersects` | `<geos/geom/Geometry.h>` | 未 prepare 的对照 |
| `Geometry::relate` | 同上 | DE-9IM 字符串 |
| `std::chrono::steady_clock` | `<chrono>` | 毫秒计时 |

**不要调用** `Geometry::intersection` 本阶段任务不需要叠加求交几何。

### 建议日志

```text
grid_n=...
hits_prepared=... prepared_ms=...
hits_naive=... naive_ms=...
DE-9IM=...          # 完成步骤 D 后
```

### 期望

- Frog Pond 在 Playground 上落在 Common 多边形内，`within` 为真。  
- 多数网格点在 Garden 外，`hits` 小于 `grid_n` 属正常。  
- `prepared_ms` 与 `naive_ms` 谁更短视点数与机器而定；两趟 `hits` 必须一致。

### 过关

- [ ] 实现步骤 A–C，且两趟 `hits` 一致。  
- [ ] 日志含毫秒单位的 `prepared_ms` 与 `naive_ms`。  
- [ ] 能解释 `within(A,B)` 与 `contains(B,A)` 在点–面情形下的方向。  
- [ ] （可选）完成步骤 D 并输出 `DE-9IM=...`。

---

## 阶段 4 · 维护标段争议：Overlay 全套

**入口文件**：`examples/scenario_04_land_dispute.cpp`  
**对应 Learning**：阶段 4（叠加分析 Overlay）

### 学习目标

对面要素熟练使用五种叠置运算，并用面积恒等式做自检；与阶段 0 的 `intersection` 面积对照。

### 情景

律所需要 **MaintZoneA ∩ MaintZoneB** 争议面积，以及各自独占区、并集，用于合同解释。

### 实现步骤

1. `read`：`kMaintZoneA`、`kMaintZoneB`。
2. 依次计算并保存面积（`getArea()`，平方度）：
   - `dispute = A->intersection(B)`
   - `a_only = A->difference(B)`
   - `b_only = B->difference(A)`
   - `u = A->Union(B)`（注意 GEOS 中大小写：`Union` 成员函数）
   - `sym = A->symDifference(B)`
3. 打印五行：`dispute_area_deg2`、`a_only_...`、`b_only_...`、`union_...`、`symdiff_...`。
4. 验证 `area(a_only) + area(b_only) + area(dispute) ≈ area(u)`（容差可用 `1e-9` 量级相对误差或绝对误差，视浮点情况调整）。
5. 将 `dispute_area_deg2` 与阶段 0 `scenario_00_bootstrap` 的交集面积比对，应一致。

### 主要 API 与头文件

| API | 头文件 | 本阶段用途 |
|-----|--------|------------|
| `Geometry::intersection` | `<geos/geom/Geometry.h>` | 争议区 |
| `Geometry::difference` | 同上 | A\B、B\A |
| `Geometry::Union` | 同上 | 并集 |
| `Geometry::symDifference` | 同上 | 对称差 |
| `Geometry::getArea` | 同上 | 五行指标 |

### Playground

先贴 A、B，再贴 `intersection` 的 WKT，目视重叠区。

### 期望（约）

- `dispute_area_deg2 ≈ 6e-6`（与阶段 0 一致）。  
- 面积恒等式在浮点容差内成立。

### 过关

- [ ] `scenario_04_land_dispute` 打印五行面积指标并完成恒等式自检。  
- [ ] 说明：Common 与 Garden 官方面不相交；**合同争议**来自 `kMaintZoneA/B` 教学层。

---

## 阶段 5 · 配送圈：度为单位 buffer（原型）

**入口文件**：`examples/scenario_05_delivery_zone.cpp`  
**对应 Learning**：阶段 5（Buffer、简化与形态）

### 学习目标

会用 `buffer` 与 `intersection` 组合出服务范围；理解 **在经纬度上直接 buffer 仅为原型**，正式米制在阶段 8。

### 情景

零售组以 **Charles St 门店**为圆心做约 500 m 配送圈原型（用度近似），再裁剪到分析区 `kZoneAdmin`；并对 **Charles Street 线**做化简以降低顶点数。

### 实现步骤

1. `read`：`kStoreCharles`、`kZoneAdmin`、`kCharlesSt`。
2. 设 `buf_deg = 0.00449`（波士顿纬度约 42.35°N 时，500 m ÷ 111 320 m/° ≈ 0.00449°）。
3. `auto zone = store->buffer(buf_deg)->intersection(admin.get());`，对 `zone` 调用 `getArea()`，打印 `deliverable_area_deg2=...`。
4. 对 `kCharlesSt` 使用 `DouglasPeuckerSimplifier::simplify(geom, tolerance)`，`tolerance` 可取 `1e-4`（度）；对比简化前后 `getNumPoints()` 或写出 WKT 目视。

### 主要 API 与头文件

| API | 头文件 | 本阶段用途 |
|-----|--------|------------|
| `Geometry::buffer` | `<geos/geom/Geometry.h>` | 点 buffer 成面 |
| `Geometry::intersection` | 同上 | 与分析区裁剪 |
| `DouglasPeuckerSimplifier::simplify` | `<geos/simplify/DouglasPeuckerSimplifier.h>` | 线简化 |
| `Geometry::getArea` / `getNumPoints` | `<geos/geom/Geometry.h>` | 面积与顶点统计 |

### Playground

buffer 结果应套在 Charles St 门店附近，经 `kZoneAdmin` 裁剪后仍完全落在分析区内。

### 过关

- [ ] 输出 `deliverable_area_deg2=...`。  
- [ ] 输出简化前后 Charles St 顶点数或 WKT 片段。  
- [ ] 能说明米制 buffer 应在 EPSG:26986 重做（阶段 8）。

---

## 阶段 6 · 质控：Common 北侧脏图斑

**入口文件**：`examples/scenario_06_qc_makevalid.cpp`  
**对应 Learning**：阶段 6（有效性与修复）

### 学习目标

会用 `isValid` 与 `makeValid` 处理自交多边形，并记录修复前后指标。

### 情景

Common 北部普查图斑 `kParcelDirty` 自交，入库前必须修复并复检。

### 实现步骤

1. `read`：`kParcelDirty`。
2. 打印 `dirty_before_valid=` 与 `geom->isValid()` 结果（期望 `false`）。
3. `auto fixed = geom->makeValid();`（或等价 API，以本机头文件为准）。
4. 打印 `dirty_after_valid=` 与 `fixed->isValid()`（期望 `true`）。
5. 比较修复前后 `getArea()`、`getNumPoints()`（或顶点数），各打一行。

### 主要 API 与头文件

| API | 头文件 | 本阶段用途 |
|-----|--------|------------|
| `Geometry::isValid` | `<geos/geom/Geometry.h>` | 入库前检查 |
| `Geometry::makeValid` | 同上 | 修复自交等 |
| `Geometry::getArea` / `getNumPoints` | 同上 | 修复前后对比 |

### Playground

脏多边形在 Playground 上常呈蝴蝶结自交；修复后贴新 WKT 对比。

### 过关

- [ ] 日志含 `dirty_before_valid=false` 与 `dirty_after_valid=true`。  
- [ ] 能用一句话对照 PostGIS `ST_IsValid` / `ST_MakeValid` 与 GEOS 语义。

---

## 阶段 7 · C API：争议面积微服务

**入口文件**：`examples/scenario_07_c_api.cpp`  
**对应 Learning**：阶段 7（C API 与跨库集成）

### 学习目标

用 **C API** 复现阶段 0/4 的争议交集面积，理解 `GEOSGeom` 所有权与 `geos_c` 在 PostGIS 等组件中的角色。

### 情景

门户后端为 C 栈，只需返回 MaintZone 叠置面积标量，不必引入完整 C++ `geos::` 接口。

### 实现步骤

1. 包含 `<geos_c.h>`；按需使用 `GEOS_init_r` / `GEOS_finish_r`（多线程环境见 Learning「常见坑」）。
2. 用 `GEOSWKTReader_read` 读入 `kMaintZoneA`、`kMaintZoneB` 的 WKT 字符串。
3. `GEOSIntersection` 得到交集几何，`GEOSArea` 读面积。
4. 对 `GEOSGeom` 调用 `GEOSGeom_destroy` 释放，避免泄漏。
5. 打印面积并与阶段 4 C++ `dispute_area_deg2` 比较，相对误差 < 1e−9。

### 主要 API 与头文件

| API | 头文件 | 本阶段用途 |
|-----|--------|------------|
| `GEOSWKTReader_read` | `<geos_c.h>` | 读 WKT |
| `GEOSIntersection` | 同上 | 叠置交集 |
| `GEOSArea` | 同上 | 面积 |
| `GEOSGeom_destroy` | 同上 | 释放几何 |

### 过关

- [ ] C API 面积与 C++ 阶段 4 一致（相对误差 < 1e−9）。  
- [ ] 能说明何时用 C++ API、何时必须 `libgeos_c`（如 PostGIS）。

---

## 阶段 8 · 米制交付：EPSG:26986 与官方英亩

**入口文件**：`examples/scenario_08_handoff.cpp`（概念作业与可选实现）  
**对应 Learning**：阶段 8（坐标参考系与实战 GIS 链路）

### 学习目标

画出 **OGR → PROJ → GEOS → 报表** 数据流；在米制投影下算面积与 buffer，与阶段 5 的「度 buffer 原型」对比。

### 情景

报表需对照市政府 Open Space 的 `ACRES` 字段，必须在 **Massachusetts Mainland（EPSG:26986）** 下算面积；GEOS 仍负责中段几何运算，**不负责** CRS 变换。

### 实现步骤（可按能力分档）

**必做（概念）**

1. 在 `scenario_08_handoff` 或笔记中画数据流：`WKT/EPSG:4326` → **PROJ** 变换 → GEOS `getArea()` → m² → 英亩（÷ 4046.86）。
2. 写清阶段 1–5 在 4326 下仍以拓扑与 Playground 为主的理由；米制交付在本阶段完成。

**选做（需 PROJ / GDAL）**

1. 将 `kBostonCommon` 变换到 EPSG:26986 后 `getArea()`，与官方 **≈45.74 acre** 比数量级（本仓库简化为 14 顶点，不会精确相等）。
2. 在 26986 下对 `kStoreCharles` 做 **500 m** `buffer`，与阶段 5 的 `buf_deg` 结果对比形状与面积数量级。
3. API 方向：`OGRGeometry::transform` + `SpatialReference`（GDAL），或 PROJ `proj_trans`；GEOS 段仍为 `buffer` / `getArea`。

### 主要 API（链路段）

| 环节 | 典型 API | 说明 |
|------|----------|------|
| 读数据 | GDAL `OGR` | 可选；本教程也可继续用 WKT 常量 |
| 变换 CRS | PROJ / `OGRGeometry::transform` | 4326 → 26986 |
| 几何运算 | GEOS `buffer`、`getArea` | 与阶段 5 相同，坐标已为米 |

### Playground 分工

| 用途 | 工具 |
|------|------|
| 4326 拓扑、故事讲述 | OSM WKT Playground |
| 26986 米制面积 / buffer | Spatial-Sandbox 或 wktmap 选 EPSG:26986 |

### 过关

- [ ] 笔记或 Mermaid：`GeoJSON(4326) → PROJ → GEOS → 报表 acre`。  
- [ ] 能解释阶段 1–5 使用 4326 的合理性与本阶段补齐米制的原因。

---

## 阶段 9 · 读源码：OverlayNG 与官方测试

**入口文件**：`examples/scenario_09_read_source.cpp`  
**对应 Learning**：阶段 9（读源码与测试驱动）

### 学习目标

能把 C++ 调用面对应到 `operation/overlay` 实现入口，并会用 GEOS 官方测试作行为参考。

### 情景

阶段 4 若在更碎的数据上 `Union` 出异常，导师会指向 **OverlayNG** 与单元测试；本阶段不要求改 GEOS 源码，要求会**读**与**跟测**。

### 实现步骤

1. 克隆 [libgeos/geos](https://github.com/libgeos/geos)，浏览 `tests/unit/operation/overlay/` 目录结构。
2. 从本仓库 `Geometry::intersection` 在调试器中步入，记录 ≥3 层栈名到笔记（至 `overlay` 相关类为止即可）。
3. 将 `kMaintZoneA`、`kMaintZoneB` WKT 写入个人 gtest 或 Markdown，断言 `intersection` 面积 ≈ 6e−6。
4. 在 `scenario_09_read_source.cpp` 打印本机 `GEOSversion()`、建议运行的 `ctest -R overlay`（或等价过滤）提示。
5. 阅读当前版本 Release Notes 中与 `MakeValid` 或 `OverlayNG` 相关的一条变更摘要。

### 主要查阅位置（非必调 API）

| 位置 | 用途 |
|------|------|
| `src/operation/overlay/` | 叠置实现 |
| `include/geos/operation/overlay/snapng/` 等 | OverlayNG（视版本路径略有不同） |
| `tests/unit/operation/overlay/` | 行为金标准 |

### 过关

- [ ] 笔记含 ≥3 层 `intersection` 调用栈。  
- [ ] 记录本机 GEOS 版本与一条相关 changelog。  
- [ ] （可选）本地跑通一条 overlay 相关 `ctest`。

---

## 数据分析 DAG（故事线）

```mermaid
flowchart TB
  subgraph src [公开数据]
    AB[Analyze Boston Open Space]
    ARC[ArcGIS FeatureServer 4326]
    AB --> ARC
  end
  subgraph ingest [阶段1]
    WKT[WKT 常量 / Playground]
    WKB[WKB 缓存]
    WKT --> WKB
  end
  subgraph explore [阶段2-3]
    D[距离/凸包]
    P[within / Prepared]
  end
  subgraph core [阶段4-5]
    O[维护标段 overlay]
    B[buffer 原型 4326]
  end
  subgraph dq [阶段6]
    V[makeValid]
  end
  subgraph ship [阶段7-8]
    C[C API]
    M[EPSG:26986 英亩]
  end
  ARC --> WKT
  WKB --> D --> P --> O --> B
  WKT --> V --> B
  O --> C --> M
```

---

## 五分钟汇报提纲（对 Parks 项目组）

1. 我们的 WKT 能在 OSM Playground 上落在 **Boston Common / Public Garden**（阶段 0–1）。
2. Frog Pond **within** Common 的判定与 DE-9IM（阶段 3）。
3. Charles Street 维护标段 **争议平方度** 与 overlay 关系（阶段 4）。
4. 4326 下 buffer 原型 vs 26986 下 500 m 正式稿（阶段 5 vs 8）。
5. 脏图斑修复与 C API 服务（阶段 6–7）。

---

## 常见问题

**Q：Playground 贴入后飞到非洲？**  
A：检查是否为 `经度 纬度`，不要写成纬度在前；确认 EPSG:4326。

**Q：简化 14 顶点与官方 acres 对不上？**  
A：简化仅用于教学；精确评估请下载 CSV 中完整 `shape_wkt` 或在 26986 下算面。

**Q：Common 和 Garden 怎么不重叠争议？**  
A：真实公园边界由市政府分别维护；**合同争议**用 `kMaintZoneA/B` 教学层，在真实街道上叠置。

**Q：还想换纽约中央公园？**  
A：可改用 [Spatial-Sandbox 示例](https://spatialsandbox.app/pages/wkt-viewer) 中的 Central Park 多边形，但公开 `shape_wkt` 最省事仍是 **Analyze Boston**；本教程不再维护第二套常量。

---

## 下一步

1. 创建 `data/scenario_wkt.hpp`（复制上文）。
2. 打开 Playground，验证 **Common** 多边形落在波士顿绿块上。
3. 从 `scenario_00_bootstrap.cpp` 开始，在 [GEOS Learning.md](./GEOS%20Learning.md) 勾选阶段 0。

情景源文件位于 `examples/scenario_*.cpp`，由根目录 `CMakeLists.txt` 统一生成可执行目标。