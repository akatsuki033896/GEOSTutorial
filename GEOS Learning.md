# GEOS 学习计划（macOS + CMake）

面向已有 C++ 基础、希望系统学习**地理计算引擎 / GIS 底层几何库**的开发者。本仓库 `GEOSDemo` 已链接 `GEOS::geos` 与 `GEOS::geos_c`，`main.cpp` 完成了 WKT 读取与 `intersection` 的最小闭环，后续练习可在此项目上增量扩展。

---

## 学习目标

完成本计划后，你应能够：

1. 用 GEOS C++ API 完成常见矢量几何的创建、序列化、关系判断与叠加分析。
2. 理解 GEOS 在 GIS 栈中的位置（与 [PROJ](https://proj.org/)、[GDAL/OGR](https://gdal.org/)、PostGIS、QGIS 等的关系）。
3. 知道**平面几何时**与**地理坐标（经纬度）**使用时的差异与风险。
4. 具备阅读 GEOS 源码目录结构与关键算法入口的能力，并能用 CMake 组织多示例学习与调试。

---

## 前置知识（建议先补缺口）

| 领域 | 内容 | 说明 |
|------|------|------|
| C++ | 智能指针、`unique_ptr` 所有权、RAII | GEOS 几何对象多为工厂创建 + `unique_ptr` 传递 |
| 线性代数（浅） | 点、向量、叉积判断左右/相交 | 有助于读 `geomgraph` / 求交实现 |
| GIS 概念 | 矢量 vs 栅格、要素、属性、CRS | GEOS 只管**几何与拓扑**，不管投影与属性库 |
| 格式 | WKT / WKB、Simple Features | GEOS IO 模块与 OGC 规范对齐 |
| 工具 | `cmake --preset` 或 `cmake -B build && cmake --build build`、lldb | 本仓库已在 macOS 用 Ninja 构建 |

**坐标重要原则**：GEOS 默认在**笛卡尔平面**上运算。经纬度直接当 `(x,y)` 做 buffer/面积在业务上常常是错的；实战里通常是 **PROJ 转到米制投影 → GEOS → 再转回**。学习计划里会单独设一章。

---

## GEOS 在生态中的位置

```mermaid
flowchart LR
  App[你的应用 / 服务]
  GDAL[GDAL / OGR]
  GEOS[GEOS]
  PROJ[PROJ]
  DB[(PostGIS 等)]
  App --> GDAL
  App --> GEOS
  GDAL --> GEOS
  DB --> GEOS
  GDAL --> PROJ
  App --> PROJ
```

- **GEOS**：JTS 的 C/C++ 移植，负责 predicates、overlay、buffer、validity 等。
- **C++ API**（`geos::`）：类型安全，适合你的学习与原生集成。
- **C API**（`geos_c`）：ABI 稳定，PostGIS、多数语言绑定走 C API。
- 本仓库同时链接两者，便于对比；日常练习优先 C++，需要与 C 库对接时再写一小段 C API 示例。

---

## 源码与文档导航（边学边查）

| 资源 | 用途 |
|------|------|
| [GEOS 官方文档](https://libgeos.org/) | API、版本说明、C API 索引 |
| [Doxygen（按版本）](https://libgeos.org/doxygen/) | 类与模块浏览 |
| 安装路径或 Homebrew 源码：`include/geos/` | 头文件即“模块地图” |
| GitHub `libgeos/geos` | `src/` 算法实现、`tests/` 行为金标准 |

**建议目录心智模型**：

- `geom/`：点线面、工厂、`Geometry` 层次
- `io/`：WKT、WKB、GeoJSON（视版本）
- `operation/`：`buffer`、`overlay`、`relate`、`valid`、`predicate` 等
- `geomgraph/`、`noding/`：求交、拓扑图（读源码第二阶段再看）

---

## 仓库实践约定（推荐）

随着阶段推进，将单文件 demo 拆成可编译的小示例（仍用一个 `CMakeLists.txt` 即可）：

```text
GEOS/
├── GEOS学习计划.md
├── CMakeLists.txt             # GEOSDemo + scenario_00 … scenario_09
├── main.cpp
├── data/scenario_wkt.hpp
└── examples/
    ├── scenario_00_bootstrap.cpp
    └── … scenario_09_read_source.cpp
```

根目录 `CMakeLists.txt` 中 `SCENARIO_TARGETS` 列表统一注册情景示例；`data/` 通过 `target_include_directories` 供给 `#include "scenario_wkt.hpp"`。

---

## 分阶段学习路径

### 阶段 0：环境与调试（约 0.5 天）

**目标**：巩固本仓库构建，确认 GEOS 版本与 API 差异。

- [x] 执行构建并运行 `GEOSDemo`，记下输出的相交多边形 WKT。
- [x] 打印 GEOS 版本（C API：`GEOSversion()`；或查阅 `geos/version.h`）。
- [x] 用 lldb 在 `WKTReader::read` / `intersection` 处下断点，观察 `Geometry` 实际类型（`Polygon`）。
- [x] 确认只链接 C++ 时是否仍能工作；理解 `GEOS::geos_c` 何时必要（写 PostGIS 插件、C 绑定才刚需）。

**过关标准**：能独立新增一个 `examples/01_*.cpp` 并在 CMake 里注册目标。

---

### 阶段 1：几何模型与 IO（约 3–5 天）

**目标**：不依赖 WKT 字符串，用代码构造几何，并熟练 WKT/WKB 往返。

**知识点**：

- `GeometryFactory`、`PrecisionModel`（浮点精度、网格化思想浅尝即可）
- `Coordinate` / `CoordinateSequence`
- 类型：`Point`、`LineString`、`LinearRing`、`Polygon`、`Multi*`、`GeometryCollection`
- `Envelope`（外包矩形）、`getArea()`、`getLength()`、`getCentroid()`
- `WKTReader` / `WKTWriter`、`WKBReader` / `WKBWriter`

**练习**：

1. 用坐标序列构造正方形与带洞多边形（`Polygon` 外环 CCW、内环 CW 习惯与 `isValid()` 结果）。
2. 实现“读取文件中的 WKT → 输出 WKB 十六进制 → 再读回比对”。
3. 对同一几何输出 `toString()` 与 WKT，理解维度与 `Z/M`（若版本支持）开关。

**过关标准**：能解释 `Geometry` 为何用 `unique_ptr`，以及工厂指针生命周期为何要传给 `WKTReader`。

---

### 阶段 2：度量与基本变换（约 2–3 天）

**目标**：掌握仿射与简单度量，为 buffer 打基础。

**知识点**：

- `Geometry::distance`、`isWithinDistance`（版本 API 略有差异，以本机头文件为准）
- `getEnvelope`、`union` 外包矩形（注意与 overlay `Union` 区分）
- 凸包：`ConvexHull` 或 `Geometry::convexHull()`
- 中心点：`getCentroid()` vs 标签点（业务常用，GEOS 提供 InteriorPoint 相关 API）

**练习**：

1. 一组随机点求凸包，写出 WKT。
2. 两几何距离与最近点（`DistanceOp` 或等价 API，查 Doxygen）。

**过关标准**：能区分**欧氏距离**与之后 GIS 里沿道路网络距离（后者不在 GEOS 内）。

---

### 阶段 3：空间关系与 DE-9IM（约 5–7 天）

**目标**：掌握 OGC 九交模型与常用谓词，这是 GIS 筛选与空间索引的理论基础。

**知识点**：

- `relate()`、`RelateOp`、`IntersectionMatrix`
- 谓词：`disjoint`、`touches`、`crosses`、`within`、`contains`、`overlaps`、`covers`、`coveredBy`、`equals`
- `PreparedGeometry` + `PreparedGeometryFactory`（谓词批量加速）

**练习**：

1. 为八种典型情形（点-点、点-线、线-线相交、线穿多边形等）填期望的 DE-9IM 矩阵，再用 GEOS 验证。
2. 实现朴素“空间连接”：1000 个点 vs 100 个多边形，对比普通 `intersects` 与 `PreparedGeometry` 耗时。

**过关标准**：能根据业务需求选用 `within` 还是 `coveredBy`，并知道 `contains` 与 `within` 的方向性。

---

### 阶段 4：叠加分析 Overlay（约 5–7 天）

**目标**：熟练使用 `union` / `intersection` / `difference` / `symDifference`，理解你当前 `main.cpp` 中的场景。

**知识点**：

- `OverlayOp` 或 `Geometry` 成员函数（以 GEOS 3.x 推荐 API 为准）
- 线线、线面、面面 overlay 语义差异
- 结果维度可能降级（面交可能得到线或点）
- newer：**OverlayNG**（更稳的鲁棒求交，了解 `OverlayNG` / `UnaryUnionNG` 存在即可）

**练习**：

1. 扩展现有 `main.cpp`：对 A、B 再算 `difference(A,B)`、`symDifference`。
2. 两片地块 `union` 后检查是否仍 `isValid()`；若无效，记下 WKT 作为阶段 6 输入。
3. 多条线段 `UnaryUnion` 成 `MultiLineString` 或网络（理解 noding）。

**过关标准**：能画出 A、B 相交、差集结果的草图，并与程序输出 WKT 一致。

---

### 阶段 5：Buffer、简化与形态（约 5 天）

**目标**：掌握工程中极高频的 buffer 与化简。

**知识点**：

- `BufferOp` / `Geometry::buffer(distance, quadrantSegments, endCapStyle)`
- 圆角段数、尖角与负面 buffer
- `DouglasPeuckerSimplifier` / `TopologyPreservingSimplifier`
- 可选：`OffsetCurve`（版本相关）

**练习**：

1. 对线做两侧不同距离 buffer（或折线追剧形变）。
2. 复杂岸线简化前后顶点数、面积变化率统计。
3. **实验**：用经纬度坐标（如小范围 WGS84）直接 buffer 与投影到 UTM 后 buffer，对比面积数量级差异（建立“先投影再 GEOS”的直觉）。

**过关标准**：能解释 buffer 失败常见原因（非简单几何、自交）并知道用 `makeValid` 预处理。

---

### 阶段 6：有效性与修复（约 3–5 天）

**目标**：处理脏数据，与生产环境对齐。

**知识点**：

- `isValid()`、`isSimple()`（线）、`ValidationError`
- `MakeValid`、修复自交多边形
- `Polygonizer`：从线网构面
- `SnapRounding` / 精度网格（了解）

**练习**：

1. 构造蝴蝶结形自交多边形，`isValid` 为 false，`makeValid` 后输出。
2. 一组闭合线 `Polygonizer` 出面，与属性关联（属性在 GEOS 外自建 `std::map` 即可）。

**过关标准**：能描述 PostGIS `ST_MakeValid` 与 GEOS `makeValid` 的工程对应关系。

---

### 阶段 7：C API 与跨库集成（约 3–5 天）

**目标**：理解与 GDAL/PostGIS 同款边界，便于读绑定代码。

**知识点**：

- `GEOS_init_r` / 上下文 `GEOSContextHandle_t`（线程）
- `GEOSGeom` 所有权、`GEOSGeom_destroy`
- WKT/WKB 的 C 接口与错误处理 `GEOSException`
- 只读使用 GDAL：用 OGR 读 Shapefile/GeoJSON，几何转 WKT 再喂给 GEOS（可选依赖 GDAL）

**练习**：

1. 用 C API 重写阶段 1 的“读 WKT → 面积”。
2. （可选）CMake `find_package(GDAL)` 读一个本地 GeoJSON，对首个面要素做 buffer。

**过关标准**：能说明何时选 C++ API、何时必须 C API。

---

### 阶段 8：坐标参考系与实战 GIS 链路（约 5–7 天，与 GEOS 并行）

**目标**：从“几何库”升级到“地理信息开发者”视角。

**知识点**（主要在 PROJ + GDAL，GEOS 只出现在链路中段）：

- CRS、EPSG 代码、WGS84 vs 工程投影
- 工作流程：**OGR 读数 → PROJ 变换坐标 → GEOS 运算 → 写回**
- 瓦片、空间索引（R-tree）在 GEOS 外（SQLite/PostGIS）；GEOS 负责 bbox 相交等谓词

**练习**：

1. 同城两个 Shapefile 不同 CRS，统一投影后求交集面积（平方米）。
2. 阅读 PostGIS 文档中哪些 `ST_*` 由 GEOS 支撑（如 `ST_Intersection`）。

**过关标准**：能独立画出数据从文件到“平方米面积”的数据流图。

---

### 阶段 9：读源码与测试驱动（约 1–2 周，可持续）

**目标**：具备跟进社区与排障能力。

**建议路径**：

1. 从 `operation/overlay` 或 `operation/buffer` 入口读调用栈，不追求一次读懂全部分支。
2. 本地克隆 `libgeos/geos`，用其 `ctest` 跑与你相关的用例（如 `test/unit/operation/overlay`）。
3. 为你写过的每个 `examples/*.cpp` 写一条最小断言（面积、顶点数、谓词真值），形成个人回归集。

**过关标准**：能根据失败用例在 GEOS `tests/xmltest` 或 unit test 里找到类似案例。

---

## 建议时间线（业余学习）

| 周次 | 阶段 | 重点产出 |
|------|------|----------|
| 第 1 周 | 0–1 | `examples/01_wkt_wkb.cpp`、构造多边形与洞 |
| 第 2 周 | 2–3 | 谓词表 + `PreparedGeometry` 小基准 |
| 第 3 周 | 4 | 扩展 overlay 示例，对照手绘图 |
| 第 4 周 | 5–6 | buffer + makeValid + 投影对比实验 |
| 第 5 周 | 7–8 | C API 示例 + OGR/PROJ 小管线（可选） |
| 第 6 周起 | 9 | 读一个 overlay 用例源码 + 提交 issue/PR（可选） |

每周 8–12 小时可按上表推进；若全职学习可压缩到 2–3 周走完 1–6 阶段。

---

## 常见坑（macOS / GEOS）

1. **头文件**：避免过时的 `#include <geos.h>`，按模块包含（与当前 `main.cpp` 一致）。
2. **ABI**：Homebrew 升级 GEOS 后需全量重编；注意 major 版本 release notes。
3. **精度**：大坐标（投影带号加在平移量上）可考虑 `PrecisionModel` 或先减基准点（业务侧）。
4. **异常**：GEOS C++ 可能抛 `geos::util::GEOSException`，学习阶段建议捕获并打印 `what()`。
5. **线程**：多线程用 C API 的 context API 或确认文档对 C++ 工厂的线程说明。

---

## 自检清单（学完可勾）

- [ ] 独立实现：两块多边形并集、过滤所有 `within` 某区域的点
- [ ] 解释 DE-9IM 与 `relate` 输出
- [ ] 脏多边形修复 + buffer + 简化一条龙
- [ ] 说明 GEOS、PROJ、GDAL、PostGIS 各解决什么问题
- [ ] 在本仓库用 CMake 管理 ≥ 8 个可运行示例

---

## 下一步（立即可做）

1. 阅读并运行当前 `main.cpp`，手工画出相交结果。
2. 新建 `examples/01_wkt_wkb.cpp`，在 `CMakeLists.txt` 添加可执行目标。
3. 打开 [GEOS 用户手册 “Introduction”](https://libgeos.org/usage/)，对照本计划阶段 1 勾选完成项。

如需把某阶段展开为「每日任务 + 习题答案提纲」或生成 `examples/` 骨架与 CMake 片段，可以在对话中指定阶段编号继续细化。

---

*文档版本：与本地* `GEOSDemo`*（C++17、CMake 3.20+、*`find_package(GEOS CONFIG)`*）对齐。*