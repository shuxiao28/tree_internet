# 数据结构综合训练：动态最小生成树与网络可靠性分析

选题：图片版第（17）题。C++17 实现算法核心，Qt6 Widgets 实现图形界面。

实验指导：[实验指导详解（17）：动态最小生成树与网络可靠性分析](实验指导详解（17）：动态最小生成树与网络可靠性分析.pdf)

## 直接运行

双击 [mst_gui.exe](code/release/mst_gui/mst_gui.exe)。该目录已经包含 Qt 运行库和平台插件，不需要另行安装 Qt。
同目录提供 `mst_benchmark.exe`（完整压测）、`mst_demo.exe` 和 `test_core.exe`。

## 文档

- [开题方案与内部约定](开题方案_动态最小生成树与网络可靠性分析.md)
- [代码说明与构建方法](code/README.md)
- [实施计划书（已填写）](附件1_实施计划书_填写版.doc)
- [实施计划书填写版的 PDF 预览](附件1_实施计划书_填写版.pdf)
- [性能实验数据汇总](code/results/benchmark_summary.md)

## 源代码

- `code/include/` 和 `code/src/`：C++17 核心算法，不依赖 Qt；
- `code/gui/`：Qt6 界面、图形画布、动画回放和主题；
- `code/tests/test_core.cpp`：核心算法测试；
- `code/release/mst_gui/`：独立运行版本；
- `code/docs/screenshots/`：界面截图。

## 已实现内容

- Prim、Kruskal 求初始 MST，并动画演示；
- 手写堆优化 Prim、数组 Prim、邻接矩阵 Prim 与并查集 Kruskal，三种 Prim/Kruskal 权值一致；
- 10 顶点带二维坐标示例图、随机小图生成和带坐标文件存取；
- 严格/非严格次小生成树；
- 单边故障最小跨割替换边、单点故障保留剩余 MST 边的增量修复；
- Tarjan 求原图桥边和割点，输出边冗余率、桥边占比、平均容灾增量代价、次小余量；
- 稀疏图/稠密图下 Kruskal、堆 Prim、邻接矩阵 Prim 的耗时对比，以及动态修复加速比；
- 100 次边故障 + 50 次点故障的 Oracle 校验，CSV 数据和耗时曲线；
- 面向对象分层：核心库、动画事件回放、Qt 界面相互解耦。
