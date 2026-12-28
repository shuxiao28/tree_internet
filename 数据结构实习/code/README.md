# 动态最小生成树与网络可靠性分析

第（17）题：带权通信/管网拓扑的 MST 构造、动画演示、动态修复与网络可靠性分析。  
实现语言 C++17，界面 Qt6 Widgets，核心算法与界面解耦。

- 实验指导：`../实验指导详解（17）：动态最小生成树与网络可靠性分析.pdf`
- 开题与实现记录：[../开题方案_动态最小生成树与网络可靠性分析.md](../开题方案_动态最小生成树与网络可靠性分析.md)
- 实施计划书：[../附件1_实施计划书_填写版.doc](../附件1_实施计划书_填写版.doc)
- 可直接运行版本：`release/mst_gui/mst_gui.exe`（已带 Qt 运行库和平台插件）。

![主界面](docs/screenshots/01_main_window.png)

![可靠性分析](docs/screenshots/03_reliability_analysis.png)

## 已实现内容

### 1. 拓扑、图存储与文件存取

- `Graph` 维护边表、邻接表、连通分量和可选的二维顶点坐标；
- 边有唯一 id，支持删除边、删除顶点（保留/重映射坐标）、连通性检查和文本文件读写；
- 界面支持“打开图文件”和“保存图文件”，保存内容包含二维坐标；
- 演示图默认 10 顶点 15 边，含一个桥边 `4-5`；随机小图默认 12 顶点 18 边，带二维坐标；
- 图文件的 `coords` 格式与旧的无坐标格式都兼容。

### 2. 初始 MST 与动画

- 手写三种 Prim 和 Kruskal：
  - `PrimSolver`：邻接表 + 数组扫描；
  - `HeapPrimSolver`：最小堆优化 Prim；
  - `DensePrimSolver`：邻接矩阵朴素 Prim；
  - `KruskalSolver`：排序 + 并查集。
- 算法产生统一的事件队列（考察边、接受/拒绝边、选点、更新 key、并查集合并），Qt 界面用 `QTimer` 回放；
- 界面支持播放/暂停、单步、重置和速度调节，初始 MST 动画与算法计算解耦；
- 动画页使用堆优化 Prim；性能实验比较三种 Prim 与 Kruskal；
- 画布优先使用顶点二维坐标，缺少坐标时退回圆形布局。

### 3. 次小生成树

- 同时实现**严格次小**和**非严格次小**；
- 从每个 MST 顶点出发遍历树，维护路径最大边和严格次大边；
- 枚举非树边计算候选权值，取最小值并记录加入/替换边；
- 基础复杂度 `O(V^2+E)`；测试覆盖等权边和随机小图穷举。

### 4. 动态故障修复

- `DynamicMSTEngine` 在构造时缓存初始 MST 和按权值预排序的非树边；
- 单边故障：
  - 非树边故障 O(1) 判定，MST 不变；
  - 树边故障用剩余 MST 边划分割，扫描预排序非树边，第一条跨割边即最小替换边；无替换则网络断开；
- 单点故障：
  - 用剩余 MST 边初始化并查集；
  - 扫描预排序非树边增量合并，跳过与故障点关联的边；
  - 若无法连通，则报告割点/断网；
- 单点故障结果与“删除故障点后全量重跑 MST”的 Oracle 已通过随机测试和命令行大样本测试；
- 界面中用红色标出故障边/顶点，并高亮修复后的 MST。

### 5. 网络可靠性

- Tarjan 算法求原图桥边和割点；
- 输出边冗余率、桥边占比、割点列表、平均容灾增量代价、严格/非严格次小生成树冗余余量；
- 界面高亮桥边（紫色虚线）和割点（橙色外圈）；
- 桥边/割点在小图上与逐条删边/删点、全图重跑等朴素方法对照。

### 6. 性能实验与 Oracle

- 稀疏图 `V=500,1000,2000,5000`，`E=3V`；
- 稠密图 `V=200,500,1000,2000`，`E=V(V-1)/4`；
- 动态修复加速比测试图 `V=2000, E=10000`；
- Release/`-O2`、`std::chrono::steady_clock`，数据生成不计时；
- 100 次随机边故障 + 50 次随机顶点故障对照全量重跑 Oracle；
- 输出 `benchmark_mst.csv`、`benchmark_dynamic.csv`；
- 完整结果与分析见 [`results/benchmark_summary.md`](results/benchmark_summary.md)，耗时曲线由 [`tools/plot_benchmark.py`](tools/plot_benchmark.py) 生成。

界面“性能实验”页为快速对比（`n=80,160,240`，每个规模 5 次取中位数），完整实验运行 `mst_benchmark` 命令行程序。

## 目录结构

```text
code/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── animation.hpp
│   ├── animation_playback.hpp
│   ├── dynamic_mst.hpp
│   ├── graph.hpp
│   ├── graph_generator.hpp
│   ├── graph_io.hpp
│   ├── mst.hpp
│   ├── reliability.hpp
│   ├── second_mst.hpp
│   └── union_find.hpp
├── src/
│   ├── animation_playback.cpp
│   ├── benchmark_main.cpp
│   ├── dynamic_mst.cpp
│   ├── graph.cpp
│   ├── graph_generator.cpp
│   ├── graph_io.cpp
│   ├── mst.cpp
│   ├── second_mst.cpp
│   ├── reliability.cpp
│   └── main.cpp
├── gui/
│   ├── main.cpp
│   ├── main_window.hpp/.cpp
│   ├── graph_canvas.hpp/.cpp
│   └── theme.hpp/.cpp
├── tests/
│   ├── test_core.cpp
│   └── gui_capture.cpp       # 窗口截图/冒烟测试（当前辅助用）
├── data/
│   └── sample_graph.txt      # 10 顶点带坐标示例图
├── docs/screenshots/
├── results/                  # CSV、汇总与分析图
├── tools/plot_benchmark.py
├── release/mst_gui/          # 带运行库的独立运行目录
└── README.md
```

## 构建要求

- C++17 编译器（MinGW-w64 或 MSVC）；
- Qt 6 Widgets（验证环境：Qt 6.8.0 + MinGW 13.1.0）；
- CMake 3.16 或更高；
- 建议将 Qt、MinGW 和工程放在**纯英文路径**，避免 MinGW 工具链在含中文的中转路径上找不到内部库。

如果 CMake 或 `mingw32-make` 在含中文的工程路径下报“系统找不到指定的文件”，请把整个 `code/` 目录复制到纯英文路径（例如 `C:\Projects\mst`）后再构建。

## CMake 构建

```bash
cmake -S . -B build -G "MinGW Makefiles" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="C:/Qt/6.8.0/mingw_64"
cmake --build build
ctest --test-dir build --output-on-failure
```

生成后运行：

```bat
build\mst_demo.exe
build\test_core.exe
build\mst_benchmark.exe
build\gui\mst_gui.exe
```

使用 Visual Studio 生成器时，把 `-G` 换成对应生成器，并将 `CMAKE_PREFIX_PATH` 指向 Qt 的 `msvc2022_64` 目录。

如果只需要核心算法和测试，不构建 GUI：

```bash
cmake -S . -B build -DMST_BUILD_GUI=OFF
cmake --build build
```

找不到 Qt6 时，CMake 会跳过 GUI 目标，核心库、测试和 `mst_benchmark` 仍可构建；也可以直接传 `-DMST_BUILD_GUI=OFF` 避免提示。

## 命令行压测

```bat
build\mst_benchmark.exe --quick
build\mst_benchmark.exe
```

- `--quick` 使用缩小规模，适合快速检查；
- 默认运行指导中的三组完整实验，输出 `benchmark_mst.csv`、`benchmark_dynamic.csv` 到当前目录；
- 同时输出 MST 权值一致性、100/50 次故障的 Oracle 校验结果和动态修复加速比。

本环境完整实验数据已放在 `results/`。

## 独立运行版本

`release/mst_gui/mst_gui.exe` 由 Qt 的 `windeployqt` 部署，包含 Qt 运行库、平台插件和 MinGW 运行库，不需要系统安装 Qt。  
同目录还提供 `mst_benchmark.exe`、`mst_demo.exe` 和 `test_core.exe`；`sample_graph.txt` 是可打开的示例图。

如需重新部署：

```bat
windeployqt --release --compiler-runtime --no-translations ^
  --dir release\mst_gui build\mst_gui.exe
```

## 图文件格式

带二维坐标的格式：

```text
# 以 # 开头的行是注释
10 15 coords
0 60 860
1 170 1000
2 250 835
...
0 1 4
1 2 3
...
```

- 第一行：`顶点数 边数 coords`；
- 接下来 n 行：`x y`（浮点坐标）；
- 再接下来 m 行：`u v 权值`；
- 顶点编号为 `0..n-1`；
- 旧格式 `顶点数 边数` + m 行边仍然兼容。

示例见 `data/sample_graph.txt`。

## 核心接口

```cpp
class MSTSolver {
public:
    virtual std::string name() const = 0;
    virtual MSTResult solve(const Graph& graph, bool recordEvents = false) const = 0;
};

class HeapPrimSolver : public MSTSolver { ... };
class DensePrimSolver : public MSTSolver { ... };
class KruskalSolver : public MSTSolver { ... };

class SecondMSTSolver {
public:
    SecondMSTResult solve(const Graph& graph,
                          const MSTResult& mst,
                          bool strict = true) const;
};

class DynamicMSTEngine {
public:
    explicit DynamicMSTEngine(const Graph& graph, const MSTResult& initialMst);

    EdgeFailureResult repairEdge(int edgeId) const;
    VertexFailureResult repairVertex(int vertexId) const;
};

class ReliabilityAnalyzer {
public:
    std::vector<int> findBridges(const Graph& graph) const;
    std::vector<int> findCutVertices(const Graph& graph) const;
    RedundancyInfo analyzeRedundancy(
        const Graph& graph, const MSTResult& initialMst) const;
    EdgeFailureResult analyzeEdgeFailure(
        const Graph& graph, int edgeId, const MSTResult& initialMst) const;
    VertexFailureResult analyzeVertexFailure(
        const Graph& graph, int vertexId, const MSTResult& initialMst) const;
};
```

算法通过 `recordEvents` 控制是否记录动画事件；性能实验使用 `false`，避免事件构造影响计时。

## 当前内部约定

- 初始图按无向带权图处理；底层 `Graph` 允许平行边；
- `Prim`、`Kruskal` 在不连通图上返回 `connected = false`，不返回部分生成森林；
- 初始 MST 的三种 Prim 和 Kruskal 总权值一致；
- `SecondMST` 同时支持严格和非严格模式；树路径上的“最大/严格次大”处理等权边；
- 单边故障：非树边故障 MST 不变；树边故障寻找最小替换边；无替换边则报告断开；
- 单点故障：删除顶点及关联边，保留剩余 MST 边增量修复；若不能连通则说明故障点为割点；
- 桥边和割点均指原网络中的对象；
- 动画只要求初始 MST；故障修复、次小生成树和桥边以结果/高亮展示，没有做故障过程的逐帧动画；
- 尚未实现在线边权修改、任意边增删的全动态 MST；指导只要求故障后的修复。

说明：`VertexFailureResult.remainingGraph` 的顶点已重新编号，`newToOldVertex` / `oldToNewVertex` 用于映射回原图；`VertexFailureResult.mst.edgeIds` 保存的是**原图边 ID**，便于界面高亮修复后的 MST。

## 测试与验证

`test_core.cpp` 覆盖：

- 图基础操作、删除边、删除顶点、空图和不连通图；
- Prim（数组/堆/矩阵）与 Kruskal 权值一致性、事件记录开关；
- 动画事件回放与最终 MST 一致性；
- 严格/非严格次小生成树，包括相等权值的情况；
- 桥边与朴素删边法、割点与朴素删点法的一致性；
- 单边/单点故障与重新计算结果的对比；
- 随机图生成、带坐标图文本读写；
- 随机小图上的穷举 MST、穷举次小生成树和随机故障验证。

当前验证：`test_core.exe` 输出 `All core tests passed.`。  
完整压测：100 次边故障和 50 次点故障的 Oracle 全部通过。  
界面已通过启动、Prim 动画、次小生成树、单边/单点故障、桥边/割点高亮和性能实验的窗口冒烟测试。

## 尚未完成

- 最终实验报告、性能曲线报告排版和演示视频；
- 画布上直接点击选择故障边/点（当前通过下拉框指定，满足“点击或指定”中的指定方式）；
- 故障修复过程的逐帧动画；
- 在线边权修改、任意边增删的全动态 MST（不在本次指导要求内）。
