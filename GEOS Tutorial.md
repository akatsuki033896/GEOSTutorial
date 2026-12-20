# GEOS 情景教程：波士顿 Common 片区开放空间分析

> 配套文档：[GEOS学习计划.md](./GEOS学习计划.md)  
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

下面九节 = 学习计划九个阶段。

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

## 阶段 0 · 入职验收：版本 + 公园相交烟测

### 情景

先确认 GEOS 与 **WGS84 WKT** 管线正常，再用维护标段 A/B 算争议面积

### 任务

1. 构建运行 `GEOSDemo`（仍为笛卡尔 demo 可保留）；另建 `scenario_00_bootstrap.cpp` 读 `kMaintZoneA/B`。
2. 打印 `GEOSversion()` 与 `intersection` 的 WKT。
3. **Playground**：分别贴 A、B 多边形，确认叠置在 Charles Street 西侧。

### 期望（约）

- 争议区域为矩形叠置：`intersection` 的 `getArea()` ≈ **6×10⁻⁶ 平方度**（宽 0.002° × 高 0.003°）。  
- 在 Playground 上可见小块重叠面。

### 过关

- [x] lldb 断在 `intersection`，返回类型为 `Polygon`。  
- [x] CMake 已注册 `scenario_00_bootstrap`。

---

## 阶段 1 · 开放空间入库：WKT/WKB 清单

### 情景

从 Analyze Boston 领到 Common / Garden 的 WKT，你要产出机器可读清单，并为 **Public Garden 补上 lagoon 洞**（真实湖中岛在进阶课可做）。

### 任务

| ID | 内容 |
|----|------|
| INV-1 | 读入 `kBostonCommon`、`kPublicGardenShell` |
| INV-2 | 代码构造「外环 + `kLagoonHole`」的 `Polygon` |
| INV-3 | 全系 WKB 往返，核对 `getArea()` 相对误差 < 1e−9 |
| INV-4 | CSV 输出：`name, area_deg2, wkb_bytes` |

### Playground

- 仅外环 Garden vs 带洞版本（需自己拼 `POLYGON((外...), (洞...))`）对比湖面是否镂空。

### 过关

- [x] `scenario_01_inventory.cpp` 输出三行：Common、Garden 实心切、Garden 带洞。  
- [x] 带洞版面积 **小于** 实心版。

---

## 阶段 2 · 指标：谁离 Charles Street 更近

### 情景

两家零售 POI 谁更贴近 **Charles Street**，三 POI 的凸包占分析区比例。

### 任务

- `DistanceOp`：`kStoreCharles`、`kStoreTremont` 到 `kCharlesSt` 的最短距离（**度**，非米）。  
- 三点凸包 vs `kZoneAdmin` 面积比。

### Playground

- 同时画 `kCharlesSt` 与两点，目测谁更近（应为 Charles St 侧门店）。

### 过关

- [x] 输出 `nearest=Charles|Tremont` 与 `distance_deg=...`。  
- [x] 阶段 8 再换算米制复核。

---

## 阶段 3 · 空间筛选：Frog Pond 在不在 Common 里

### 情景

活动许可组查询：**Frog Pond** 是否落在 **Boston Common** 多边形内；并批量测点与 Garden 的 `intersects`。

### 任务

- `kFrogPond` 对 `kBostonCommon`：`within` / `contains`（方向别反）。  
- `kPublicGardenShell` 做 `PreparedGeometry`，对网格点循环 `intersects` 计时。  
- 任选 `kFrogPond` 与 `kCharlesSt` 输出 `relate()` **DE-9IM** 字符串。

### 期望

- Frog Pond 点应在 Common 内（Playground 上绿地点落在绿地多边形中）。  
- `schools_in_common` 计数为 1（若用 Frog Pond 代表）。

### 过关

- [ ] 日志含 `DE-9IM=T...` 一行。  
- [ ] 能解释 `within(A,B)` 与 `contains(B,A)` 等价关系。

---

## 阶段 4 · 维护标段争议：Overlay 全套

### 情景

律所要知道 **MaintZoneA ∩ MaintZoneB** 对应的外包面积与差集，用于合同解释。

### 任务

对 `kMaintZoneA/B` 计算：`intersection`、`difference`（双向）、`Union`、`symDifference`。  
与阶段 0 交叉验证争议面积。

### Playground

- 上色重叠区：先贴 A（半透明感靠脑补），再贴 `intersection` 结果 WKT。

### 期望（约）

- `A_only + B_only + dispute ≈ union`（平方度，浮点容差内）。  
- `dispute_area_deg2 ≈ 6e-6`。

### 过关

- [ ] `scenario_04_land_dispute.cpp` 打印五行指标。  
- [ ] 说明：Common 与 Garden **官方面**在本教程中不相交，争议来自 **维护标段** 教学层。

---

## 阶段 5 · 配送圈：度为单位 buffer（原型）

### 情景

零售组要在 **WGS84 下做原型**（上线前须投影）。以 Charles St 店为圆心，**纬度方向约 500m** 对应 **≈0.0045°** 做 buffer，再与 `kZoneAdmin` 交。

换算（波士顿纬度 ≈42.35°N）：

- 南北向：500 m ÷ 111 320 m/° ≈ **0.00449°**  
- 东西向同距离略大（可乘 `1/cos(φ)`，阶段 8 精算）

### 任务

```cpp
double buf_deg = 0.00449;
auto svc = store->buffer(buf_deg)->intersection(admin.get());
```

对 `kCharlesSt` 做 Douglas–Peucker 简化（tolerance 可用 `1e-4` 度）。

### Playground

- buffer 圈应套在 Charles St 门店附近，裁剪后仍在 `zone_admin` 内。

### 过关

- [ ] 输出 `deliverable_area_deg2=...`。  
- [ ] README 一句：**平方米 buffer 在 EPSG:26986 再做一遍**（阶段 8）。

---

## 阶段 6 · 质控：Common 北侧脏图斑

### 情景

更新 Common 北部绿地矢量时发现 `kParcelDirty` 自交，入库前 `makeValid`。

### 任务

`isValid()` → 修复 → 再验证；比较面积与顶点数。

### Playground

- 脏多边形往往自交，Playground 上折线会「打小结」；修复后贴新 WKT 对比。

### 过关

- [ ] `dirty_before_valid=false`, `after=true`。  
- [ ] 对照 PostGIS `ST_IsValid` / `ST_MakeValid` 语义写一句话。

---

## 阶段 7 · C API：争议面积微服务

### 情景

环卫部门门户（C 语言栈）只需 **MaintZone 争议面积** 数字。

### 任务

`scenario_07_c_api.cpp`：`GEOSWKTReader_read` → `GEOSIntersection` → `GEOSArea`，与阶段 4 C++ 结果一致。

### 过关

- [ ] 相对误差 < 1e−9（平方度）。  
- [ ] 说明 PostGIS 链接 `libgeos_c` 的原因。

---

## 阶段 8 · 米制交付：EPSG:26986 与官方英亩

### 情景

要对照市政府 `ACRES` 字段，必须在 **Massachusetts Mainland (EPSG:26986)** 下算面积。

### 任务（概念 + 可选实现）

1. **数据流**：WGS84 WKT（Playground / GEOS）→ **PROJ** `EPSG:4326 → EPSG:26986` → GEOS `getArea()` → m² → 英亩（÷ 4046.86）。
2. 可选：GDAL `OGRGeometry::transform` 后重算 `kBostonCommon` 面积，与 **45.74 acre** 比较数量级（简化面不会精确相等，应在同一量级）。
3. 在 **26986** 下对门店做 **500 m** buffer，与阶段 5 的度 buffer 对比 Playground（26986 需 Spatial-Sandbox 指定 CRS）。

### Playground 分工

| 用途 | 工具 |
|------|------|
| 4326 拓扑、故事讲述 | OSM WKT Playground |
| 26986 米制面积 / buffer | Spatial-Sandbox 或 wktmap 选 EPSG:26986 |

### 过关

- [ ] 手绘/ Mermaid：`GeoJSON(4326) → PROJ → GEOS → 报表 acre`。  
- [ ] 解释：为何阶段 1–5 坚持用 4326 仍合理（可视化 + 拓扑学习）。

---

## 阶段 9 · 读源码：OverlayNG 与官方测试

### 情景

阶段 4 在极端线段数据上 union 出碎片，导师指向 GEOS `OverlayNG` 测试。

### 任务

- 克隆 `libgeos/geos`，浏览 `tests/unit/operation/overlay/`。  
- 把 `kMaintZoneA/B` WKT 记入个人 gtest 或 notes。  
- `scenario_09_read_source.cpp` 打印阅读作业与 `ctest -R overlay` 提示。

### 过关

- [ ] 笔记 ≥3 层调用栈：`Geometry::intersection` → … → overlay。  
- [ ] 记录本机 GEOS 版本一条与 `MakeValid` 相关的 changelog。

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
3. 从 `scenario_00_bootstrap.cpp` 开始，在 [GEOS学习计划.md](./GEOS学习计划.md) 勾选阶段 0。

情景源文件位于 `examples/scenario_*.cpp`，由根目录 `CMakeLists.txt` 统一生成可执行目标。