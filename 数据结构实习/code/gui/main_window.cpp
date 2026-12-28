#include "main_window.hpp"

#include "dynamic_mst.hpp"
#include "graph_canvas.hpp"
#include "graph_generator.hpp"
#include "graph_io.hpp"
#include "reliability.hpp"
#include "second_mst.hpp"

#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QComboBox>
#include <QCursor>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSlider>
#include <QSplitter>
#include <QStringList>
#include <QTabWidget>
#include <QTextCursor>
#include <QTextEdit>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <map>
#include <string>
#include <vector>

namespace {

double median(std::vector<double> values) {
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const std::size_t n = values.size();
    if (n % 2 == 1) {
        return values[n / 2];
    }
    return (values[n / 2 - 1] + values[n / 2]) / 2.0;
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QString::fromUtf8("动态最小生成树与网络可靠性分析"));
    resize(1280, 860);
    setMinimumSize(1100, 720);
    setupUi();
    loadSampleGraph();
}

void MainWindow::setupUi() {
    QToolBar* toolbar = addToolBar(QString::fromUtf8("图操作"));
    toolbar->setMovable(false);

    QAction* sampleAction = toolbar->addAction(QString::fromUtf8("示例图"));
    QAction* randomAction = toolbar->addAction(QString::fromUtf8("随机小图"));
    toolbar->addSeparator();
    QAction* openAction = toolbar->addAction(QString::fromUtf8("打开图文件"));
    QAction* saveAction = toolbar->addAction(QString::fromUtf8("保存图文件"));
    connect(sampleAction, &QAction::triggered, this, [this]() { loadSampleGraph(); });
    connect(randomAction, &QAction::triggered, this, [this]() { loadRandomGraph(); });
    connect(openAction, &QAction::triggered, this, [this]() { openGraphFile(); });
    connect(saveAction, &QAction::triggered, this, [this]() { saveGraphFile(); });

    QWidget* central = new QWidget(this);
    QVBoxLayout* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(6, 6, 6, 6);

    QSplitter* vertical = new QSplitter(Qt::Vertical, central);
    QSplitter* horizontal = new QSplitter(Qt::Horizontal);

    QWidget* left = new QWidget();
    QVBoxLayout* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    canvas_ = new GraphCanvas(left);
    leftLayout->addWidget(canvas_, 1);

    QLabel* legend = new QLabel(QString::fromUtf8(
        "<span style='color:#16a34a'>■</span> 已选边　"
        "<span style='color:#f59e0b'>■</span> 当前考察　"
        "<span style='color:#ef4444'>■</span> 拒绝/故障　"
        "<span style='color:#7c3aed'>■</span> 桥边　"
        "<span style='color:#2563eb'>●</span> 已访问点　"
        "<span style='color:#d97706'>◌</span> 割点"), left);
    legend->setAlignment(Qt::AlignCenter);
    legend->setTextFormat(Qt::RichText);
    legend->setStyleSheet(QString::fromUtf8(
        "QLabel { color:#475569; font-size:12px; padding:4px; }"));
    leftLayout->addWidget(legend);

    QTabWidget* tabs = new QTabWidget();

    // ---- Tab 1：MST 动画 ----
    QWidget* animTab = new QWidget();
    QVBoxLayout* animLayout = new QVBoxLayout(animTab);

    graphInfoLabel_ = new QLabel(QString::fromUtf8("尚未载入图"));
    graphInfoLabel_->setWordWrap(true);
    graphInfoLabel_->setStyleSheet(QString::fromUtf8(
        "QLabel { font-weight:600; color:#1e293b; padding:2px; }"));
    animLayout->addWidget(graphInfoLabel_);

    QGroupBox* runGroup =
        new QGroupBox(QString::fromUtf8("初始 MST（带过程动画）"));
    QVBoxLayout* runLayout = new QVBoxLayout(runGroup);
    QHBoxLayout* runButtons = new QHBoxLayout();
    primButton_ = new QPushButton(QString::fromUtf8("Prim 动画"));
    kruskalButton_ = new QPushButton(QString::fromUtf8("Kruskal 动画"));
    runButtons->addWidget(primButton_);
    runButtons->addWidget(kruskalButton_);
    runLayout->addLayout(runButtons);
    animLayout->addWidget(runGroup);

    QGroupBox* playbackGroup = new QGroupBox(QString::fromUtf8("播放控制"));
    QVBoxLayout* playbackLayout = new QVBoxLayout(playbackGroup);
    QHBoxLayout* playbackButtons = new QHBoxLayout();
    playButton_ = new QPushButton(QString::fromUtf8("播放"));
    stepButton_ = new QPushButton(QString::fromUtf8("单步"));
    resetButton_ = new QPushButton(QString::fromUtf8("重置"));
    playbackButtons->addWidget(playButton_);
    playbackButtons->addWidget(stepButton_);
    playbackButtons->addWidget(resetButton_);
    playbackLayout->addLayout(playbackButtons);

    QHBoxLayout* speedLayout = new QHBoxLayout();
    QLabel* speedLabel = new QLabel(QString::fromUtf8("动画速度"));
    speedSlider_ = new QSlider(Qt::Horizontal);
    speedSlider_->setRange(1, 20);
    speedSlider_->setValue(6);
    speedSlider_->setToolTip(QString::fromUtf8("向右拖动加快动画"));
    speedLayout->addWidget(speedLabel);
    speedLayout->addWidget(speedSlider_, 1);
    playbackLayout->addLayout(speedLayout);
    animLayout->addWidget(playbackGroup);

    statusLabel_ = new QLabel(QString::fromUtf8("点击 Prim 或 Kruskal 开始动画"));
    statusLabel_->setWordWrap(true);
    statusLabel_->setMinimumHeight(90);
    statusLabel_->setStyleSheet(QString::fromUtf8(
        "QLabel { background:#ffffff; border:1px solid #cbd5e1; "
        "border-radius:6px; padding:8px; color:#334155; }"));
    animLayout->addWidget(statusLabel_);
    animLayout->addStretch();
    tabs->addTab(animTab, QString::fromUtf8("MST 动画"));

    // ---- Tab 2：可靠性分析 ----
    QWidget* reliabilityTab = new QWidget();
    QVBoxLayout* reliabilityLayout = new QVBoxLayout(reliabilityTab);

    QGroupBox* secondGroup = new QGroupBox(QString::fromUtf8("次小生成树"));
    QHBoxLayout* secondButtons = new QHBoxLayout(secondGroup);
    QPushButton* strictSecondButton = new QPushButton(QString::fromUtf8("严格次小"));
    QPushButton* nonStrictSecondButton =
        new QPushButton(QString::fromUtf8("非严格次小"));
    secondButtons->addWidget(strictSecondButton);
    secondButtons->addWidget(nonStrictSecondButton);
    reliabilityLayout->addWidget(secondGroup);

    QGroupBox* networkGroup = new QGroupBox(QString::fromUtf8("网络可靠性"));
    QVBoxLayout* networkLayout = new QVBoxLayout(networkGroup);
    QLabel* networkHint = new QLabel(QString::fromUtf8(
        "分析原网络桥边、环秩、非树边数量与比例。"));
    networkHint->setWordWrap(true);
    networkLayout->addWidget(networkHint);
    QPushButton* redundancyButton =
        new QPushButton(QString::fromUtf8("分析桥边与冗余度"));
    networkLayout->addWidget(redundancyButton);
    reliabilityLayout->addWidget(networkGroup);

    QGroupBox* faultGroup = new QGroupBox(QString::fromUtf8("故障模拟"));
    QVBoxLayout* faultLayout = new QVBoxLayout(faultGroup);

    QHBoxLayout* edgeRow = new QHBoxLayout();
    edgeRow->addWidget(new QLabel(QString::fromUtf8("边故障")));
    edgeCombo_ = new QComboBox();
    edgeCombo_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    edgeRow->addWidget(edgeCombo_, 1);
    QPushButton* edgeFailureButton =
        new QPushButton(QString::fromUtf8("分析"));
    edgeRow->addWidget(edgeFailureButton);
    faultLayout->addLayout(edgeRow);

    QHBoxLayout* vertexRow = new QHBoxLayout();
    vertexRow->addWidget(new QLabel(QString::fromUtf8("点故障")));
    vertexCombo_ = new QComboBox();
    vertexCombo_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    vertexRow->addWidget(vertexCombo_, 1);
    QPushButton* vertexFailureButton =
        new QPushButton(QString::fromUtf8("分析"));
    vertexRow->addWidget(vertexFailureButton);
    faultLayout->addLayout(vertexRow);

    QPushButton* clearButton =
        new QPushButton(QString::fromUtf8("清除分析高亮"));
    faultLayout->addWidget(clearButton);
    reliabilityLayout->addWidget(faultGroup);
    reliabilityLayout->addStretch();
    tabs->addTab(reliabilityTab, QString::fromUtf8("可靠性分析"));

    // ---- Tab 3：性能实验 ----
    QWidget* benchmarkTab = new QWidget();
    QVBoxLayout* benchmarkLayout = new QVBoxLayout(benchmarkTab);
    QLabel* benchmarkHint = new QLabel(QString::fromUtf8(
        "稀疏图取 m = 3n，稠密图取 m = 0.5×n(n-1)。\n"
        "n = 80、160、240，每个规模重复 5 次，取中位数。\n"
        "本页为快速对比；完整三组压测请运行命令行 mst_benchmark。"));
    benchmarkHint->setWordWrap(true);
    benchmarkLayout->addWidget(benchmarkHint);
    QPushButton* benchmarkButton =
        new QPushButton(QString::fromUtf8("运行稀疏/稠密性能实验"));
    benchmarkLayout->addWidget(benchmarkButton);
    benchmarkLog_ = new QTextEdit();
    benchmarkLog_->setReadOnly(true);
    benchmarkLog_->setPlaceholderText(QString::fromUtf8("性能实验结果"));
    benchmarkLog_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    benchmarkLayout->addWidget(benchmarkLog_, 1);
    tabs->addTab(benchmarkTab, QString::fromUtf8("性能实验"));

    horizontal->addWidget(left);
    horizontal->addWidget(tabs);
    horizontal->setStretchFactor(0, 3);
    horizontal->setStretchFactor(1, 2);
    horizontal->setSizes({800, 440});

    log_ = new QTextEdit();
    log_->setReadOnly(true);
    log_->setPlaceholderText(QString::fromUtf8("操作日志与结果"));
    log_->setMinimumHeight(140);
    log_->setMaximumHeight(240);

    vertical->addWidget(horizontal);
    vertical->addWidget(log_);
    vertical->setStretchFactor(0, 4);
    vertical->setStretchFactor(1, 1);
    vertical->setSizes({640, 180});

    rootLayout->addWidget(vertical);
    setCentralWidget(central);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, [this]() {
        if (!playback_.step()) {
            finishAnimation();
            return;
        }
        refreshCanvasFromPlayback();
        if (playback_.finished()) {
            finishAnimation();
        }
    });

    connect(primButton_, &QPushButton::clicked, this, [this]() {
        startAnimation(true);
    });
    connect(kruskalButton_, &QPushButton::clicked, this, [this]() {
        startAnimation(false);
    });
    connect(playButton_, &QPushButton::clicked, this, [this]() {
        togglePlay();
    });
    connect(stepButton_, &QPushButton::clicked, this, [this]() {
        stepAnimation();
    });
    connect(resetButton_, &QPushButton::clicked, this, [this]() {
        resetAnimation();
    });
    connect(speedSlider_, &QSlider::valueChanged, this, [this](int) {
        updateTimerInterval();
    });
    connect(strictSecondButton, &QPushButton::clicked, this, [this]() {
        runSecondMST(true);
    });
    connect(nonStrictSecondButton, &QPushButton::clicked, this, [this]() {
        runSecondMST(false);
    });
    connect(redundancyButton, &QPushButton::clicked, this, [this]() {
        analyzeRedundancy();
    });
    connect(edgeFailureButton, &QPushButton::clicked, this, [this]() {
        analyzeEdgeFailure();
    });
    connect(vertexFailureButton, &QPushButton::clicked, this, [this]() {
        analyzeVertexFailure();
    });
    connect(clearButton, &QPushButton::clicked, this, [this]() {
        clearAnalysisHighlights();
    });
    connect(benchmarkButton, &QPushButton::clicked, this, [this]() {
        runBenchmark();
    });

    updateTimerInterval();
}

void MainWindow::loadSampleGraph() {
    mstlab::Graph graph(10);
    graph.setVertexPosition(0, 100, 180);
    graph.setVertexPosition(1, 200, 80);
    graph.setVertexPosition(2, 300, 160);
    graph.setVertexPosition(3, 230, 300);
    graph.setVertexPosition(4, 400, 230);
    graph.setVertexPosition(5, 520, 240);
    graph.setVertexPosition(6, 640, 120);
    graph.setVertexPosition(7, 750, 220);
    graph.setVertexPosition(8, 660, 380);
    graph.setVertexPosition(9, 500, 390);
    graph.addEdge(0, 1, 4);
    graph.addEdge(1, 2, 3);
    graph.addEdge(2, 3, 6);
    graph.addEdge(3, 0, 5);
    graph.addEdge(2, 4, 2);
    graph.addEdge(3, 4, 7);
    graph.addEdge(0, 2, 9);
    graph.addEdge(4, 5, 2);
    graph.addEdge(5, 6, 4);
    graph.addEdge(6, 7, 3);
    graph.addEdge(7, 8, 5);
    graph.addEdge(8, 9, 6);
    graph.addEdge(9, 5, 7);
    graph.addEdge(6, 8, 8);
    graph.addEdge(5, 7, 9);
    setGraph(graph);
    appendLog(QString::fromUtf8(
        "已载入示例网络：10 个顶点、15 条边，包含一个桥边 4-5。"));
}

void MainWindow::loadRandomGraph() {
    const unsigned seed = QRandomGenerator::global()->generate();
    mstlab::Graph graph =
        mstlab::generateRandomConnectedGraph(12, 18, seed, 1, 20);
    setGraph(graph);
    appendLog(QString::fromUtf8("已生成随机连通小图：12 个顶点、18 条边。"));
}

void MainWindow::openGraphFile() {
    const QString path = QFileDialog::getOpenFileName(
        this, QString::fromUtf8("打开图文件"), QString(),
        QString::fromUtf8("文本文件 (*.txt);;所有文件 (*)"));
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        appendLog(QString::fromUtf8("无法打开文件：") + path);
        return;
    }
    const QByteArray bytes = file.readAll();
    mstlab::Graph loaded;
    std::string error;
    if (!mstlab::parseGraphText(
            std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())),
            loaded, &error)) {
        appendLog(QString::fromUtf8("图文件解析失败：") +
                  QString::fromStdString(error));
        return;
    }

    setGraph(loaded);
    appendLog(QString::fromUtf8("已载入图文件：") + path);
}

void MainWindow::saveGraphFile() {
    const QString path = QFileDialog::getSaveFileName(
        this, QString::fromUtf8("保存图文件"),
        QString::fromUtf8("graph.txt"),
        QString::fromUtf8("文本文件 (*.txt);;所有文件 (*)"));
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        appendLog(QString::fromUtf8("无法保存文件：") + path);
        return;
    }
    const std::string text = mstlab::serializeGraphText(graph_);
    file.write(text.data(), static_cast<qint64>(text.size()));
    file.close();
    appendLog(QString::fromUtf8("已保存图文件：") + path);
}

void MainWindow::setGraph(const mstlab::Graph& graph) {
    if (timer_ != nullptr && timer_->isActive()) {
        timer_->stop();
    }
    playing_ = false;
    if (playButton_ != nullptr) {
        playButton_->setText(QString::fromUtf8("播放"));
    }
    playback_.setEvents({});

    graph_ = graph;
    canvas_->setGraph(graph_);

    const mstlab::KruskalSolver kruskal;
    currentMst_ = kruskal.solve(graph_, false);
    currentMstValid_ = currentMst_.connected;

    edgeCombo_->clear();
    for (const mstlab::Graph::Edge& edge : graph_.edges()) {
        edgeCombo_->addItem(
            QString::fromUtf8("边 %1：%2 - %3（w=%4）")
                .arg(edge.id)
                .arg(edge.u)
                .arg(edge.v)
                .arg(edge.weight),
            edge.id);
    }
    if (edgeCombo_->count() == 0) {
        edgeCombo_->addItem(QString::fromUtf8("无可用边"), -1);
    }

    vertexCombo_->clear();
    for (int vertex = 0; vertex < graph_.vertexCount(); ++vertex) {
        vertexCombo_->addItem(
            QString::fromUtf8("顶点 %1").arg(vertex), vertex);
    }
    if (vertexCombo_->count() == 0) {
        vertexCombo_->addItem(QString::fromUtf8("无可用顶点"), -1);
    }

    QString info = QString::fromUtf8("顶点 %1　|　边 %2")
                       .arg(graph_.vertexCount())
                       .arg(graph_.edgeCount());
    if (currentMstValid_) {
        info += QString::fromUtf8("　|　初始 MST 权值 %1")
                    .arg(currentMst_.totalWeight);
    } else {
        info += QString::fromUtf8("　|　图不连通，无 MST");
    }
    graphInfoLabel_->setText(info);

    log_->clear();
    appendLog(QString::fromUtf8("当前图：顶点数 %1，边数 %2。")
                  .arg(graph_.vertexCount())
                  .arg(graph_.edgeCount()));
    if (currentMstValid_) {
        appendLog(QString::fromUtf8("初始 MST 权值：%1。").arg(currentMst_.totalWeight));
    } else {
        appendLog(QString::fromUtf8(
            "当前图不连通，无法得到生成树；仍可分析桥边与冗余度。"));
    }
    statusLabel_->setText(QString::fromUtf8("点击 Prim 或 Kruskal 开始动画"));
}

void MainWindow::startAnimation(bool usePrim) {
    if (graph_.vertexCount() == 0) {
        appendLog(QString::fromUtf8("当前没有可演示的图。"));
        return;
    }
    if (timer_->isActive()) {
        timer_->stop();
    }
    playing_ = false;

    mstlab::MSTResult result;
    if (usePrim) {
        result = mstlab::HeapPrimSolver().solve(graph_, true);
    } else {
        result = mstlab::KruskalSolver().solve(graph_, true);
    }

    if (!result.connected) {
        playback_.setEvents({});
        canvas_->clearHighlights();
        appendLog(QString::fromUtf8("动画无法开始：") +
                  QString::fromStdString(result.message));
        statusLabel_->setText(QString::fromStdString(result.message));
        return;
    }

    currentMst_ = result;
    currentMstValid_ = true;
    playback_.setEvents(result.events);
    canvas_->clearHighlights();
    refreshCanvasFromPlayback();
    statusLabel_->setText(QString::fromUtf8("准备播放 %1 动画，共 %2 步。")
                              .arg(usePrim ? QString::fromUtf8("Prim")
                                           : QString::fromUtf8("Kruskal"))
                              .arg(playback_.eventCount()));
    appendLog(QString::fromUtf8("开始 %1 动画。")
                  .arg(usePrim ? QString::fromUtf8("Prim")
                               : QString::fromUtf8("Kruskal")));

    playing_ = true;
    playButton_->setText(QString::fromUtf8("暂停"));
    updateTimerInterval();
    timer_->start();
}

void MainWindow::togglePlay() {
    if (timer_->isActive()) {
        timer_->stop();
        playing_ = false;
        playButton_->setText(QString::fromUtf8("播放"));
        return;
    }
    if (playback_.eventCount() == 0) {
        appendLog(QString::fromUtf8("请先点击 Prim 动画或 Kruskal 动画。"));
        return;
    }
    if (playback_.finished()) {
        statusLabel_->setText(QString::fromUtf8("动画已结束，请重置或重新选择算法。"));
        return;
    }
    updateTimerInterval();
    timer_->start();
    playing_ = true;
    playButton_->setText(QString::fromUtf8("暂停"));
}

void MainWindow::stepAnimation() {
    if (timer_->isActive()) {
        timer_->stop();
        playing_ = false;
        playButton_->setText(QString::fromUtf8("播放"));
    }
    if (playback_.eventCount() == 0) {
        appendLog(QString::fromUtf8("请先点击 Prim 动画或 Kruskal 动画。"));
        return;
    }
    if (playback_.finished()) {
        statusLabel_->setText(QString::fromUtf8("动画已经结束。"));
        return;
    }
    playback_.step();
    refreshCanvasFromPlayback();
    if (playback_.finished()) {
        finishAnimation();
    }
}

void MainWindow::resetAnimation() {
    if (timer_->isActive()) {
        timer_->stop();
    }
    playing_ = false;
    playButton_->setText(QString::fromUtf8("播放"));
    playback_.reset();
    canvas_->clearHighlights();
    statusLabel_->setText(QString::fromUtf8("动画已重置。点击 Prim 或 Kruskal 重新开始。"));
}

void MainWindow::refreshCanvasFromPlayback() {
    const mstlab::PlaybackState& state = playback_.state();
    canvas_->setFailedEdge(-1);
    canvas_->setFailedVertex(-1);
    canvas_->setBridgeEdges({});
    canvas_->setCutVertices({});
    canvas_->setAcceptedEdges(state.acceptedEdges);
    canvas_->setRejectedEdges(state.rejectedEdges);
    canvas_->setSelectedVertices(state.selectedVertices);
    canvas_->setCurrentEdge(state.currentEdge);
    canvas_->setCurrentVertex(state.currentVertex);

    const QString description = QString::fromStdString(state.description);
    if (description.isEmpty()) {
        statusLabel_->setText(QString::fromUtf8("等待开始。"));
    } else {
        statusLabel_->setText(
            QString::fromUtf8("第 %1/%2 步：%3")
                .arg(playback_.eventIndex())
                .arg(playback_.eventCount())
                .arg(description));
    }
}

void MainWindow::finishAnimation() {
    if (timer_ != nullptr && timer_->isActive()) {
        timer_->stop();
    }
    playing_ = false;
    playButton_->setText(QString::fromUtf8("播放"));
    statusLabel_->setText(QString::fromStdString(currentMst_.message));
    appendLog(QString::fromUtf8("动画结束：") +
              QString::fromStdString(currentMst_.message));
    appendLog(QString::fromUtf8("  选中边：") +
              edgeListText(currentMst_.edgeIds));
}

void MainWindow::updateTimerInterval() {
    if (timer_ == nullptr || speedSlider_ == nullptr) {
        return;
    }
    const int speed = std::max(1, speedSlider_->value());
    timer_->setInterval(std::max(35, 900 / speed));
}

void MainWindow::stopPlaybackForAnalysis() {
    if (timer_ != nullptr && timer_->isActive()) {
        timer_->stop();
    }
    playing_ = false;
    if (playButton_ != nullptr) {
        playButton_->setText(QString::fromUtf8("播放"));
    }
    playback_.setEvents({});
}

void MainWindow::runSecondMST(bool strict) {
    if (!currentMstValid_ || !currentMst_.connected) {
        appendLog(QString::fromUtf8("当前图不连通，无法计算次小生成树。"));
        return;
    }
    stopPlaybackForAnalysis();

    const mstlab::SecondMSTSolver solver;
    const mstlab::SecondMSTResult result =
        solver.solve(graph_, currentMst_, strict);
    const QString label = strict ? QString::fromUtf8("严格次小")
                                 : QString::fromUtf8("非严格次小");
    appendLog(QString::fromUtf8("=== %1生成树 ===").arg(label));
    if (!result.exists) {
        appendLog(QString::fromUtf8("不存在%1生成树。").arg(label));
        canvas_->clearHighlights();
        statusLabel_->setText(QString::fromUtf8("不存在%1生成树。").arg(label));
        return;
    }

    canvas_->clearHighlights();
    canvas_->setAcceptedEdges(result.edgeIds);
    canvas_->setCurrentEdge(result.addedEdgeId);
    appendLog(QString::fromUtf8("权值：%1").arg(result.totalWeight));
    appendLog(QString::fromUtf8("加入：") + edgeText(result.addedEdgeId));
    appendLog(QString::fromUtf8("替换掉：") + edgeText(result.removedEdgeId));
    statusLabel_->setText(
        QString::fromUtf8("%1生成树权值：%2（橙色边为加入的边）")
            .arg(label)
            .arg(result.totalWeight));
}

void MainWindow::analyzeRedundancy() {
    stopPlaybackForAnalysis();
    const mstlab::ReliabilityAnalyzer analyzer;
    const mstlab::RedundancyInfo info =
        analyzer.analyzeRedundancy(graph_, currentMst_);

    canvas_->clearHighlights();
    canvas_->setBridgeEdges(info.bridgeEdgeIds);
    canvas_->setCutVertices(info.cutVertexIds);

    appendLog(QString::fromUtf8("=== 网络可靠性分析 ==="));
    appendLog(QString::fromUtf8("连通分量数：%1").arg(info.componentCount));
    appendLog(QString::fromUtf8("环秩 m-n+c：%1").arg(info.cycleRank));
    appendLog(QString::fromUtf8("非树边数量：%1").arg(info.nonTreeEdgeCount));
    appendLog(QString::fromUtf8("非树边占比：%1")
                  .arg(QString::number(info.nonTreeEdgeRatio, 'f', 4)));
    appendLog(QString::fromUtf8("边冗余率：%1%")
                  .arg(QString::number(info.edgeRedundancyRatePercent, 'f', 2)));
    appendLog(QString::fromUtf8("桥边数量：%1").arg(info.bridgeCount));
    appendLog(QString::fromUtf8("桥边占比：%1%")
                  .arg(QString::number(info.bridgeRatioPercent, 'f', 2)));
    appendLog(QString::fromUtf8("割点数量：%1").arg(info.cutVertexCount));
    if (info.bridgeEdgeIds.empty()) {
        appendLog(QString::fromUtf8("桥边列表：无"));
    } else {
        appendLog(QString::fromUtf8("桥边列表：") +
                  edgeListText(info.bridgeEdgeIds));
    }
    QStringList cutParts;
    for (int vertex : info.cutVertexIds) {
        cutParts.append(QString::number(vertex));
    }
    appendLog(QString::fromUtf8("割点列表：%1")
                  .arg(cutParts.isEmpty() ? QString::fromUtf8("无")
                                          : cutParts.join(QString::fromUtf8(", "))));
    if (currentMst_.connected) {
        appendLog(QString::fromUtf8("容灾平均权值增幅：%1（样本 %2 条非桥树边）")
                      .arg(QString::number(info.averageRecoveryIncrement, 'f', 3))
                      .arg(info.recoveryEdgeCount));
        appendLog(QString::fromUtf8("严格次小余量：%1%（%2）")
                      .arg(QString::number(info.strictSecondMstMarginPercent, 'f', 2))
                      .arg(info.strictSecondMstExists
                               ? QString::fromUtf8("存在")
                               : QString::fromUtf8("不存在")));
        appendLog(QString::fromUtf8("非严格次小余量：%1%（%2）")
                      .arg(QString::number(info.nonStrictSecondMstMarginPercent, 'f', 2))
                      .arg(info.nonStrictSecondMstExists
                               ? QString::fromUtf8("存在")
                               : QString::fromUtf8("不存在")));
    }
    statusLabel_->setText(
        QString::fromUtf8("桥边已用紫色虚线高亮，共 %1 条。")
            .arg(info.bridgeCount));
}

void MainWindow::analyzeEdgeFailure() {
    if (!currentMstValid_ || !currentMst_.connected) {
        appendLog(QString::fromUtf8("当前图不连通，无法基于 MST 分析单边故障。"));
        return;
    }
    const int edgeId = edgeCombo_->currentData().toInt();
    if (edgeId < 0) {
        appendLog(QString::fromUtf8("当前没有可用的边。"));
        return;
    }

    stopPlaybackForAnalysis();
    const mstlab::DynamicMSTEngine engine(graph_, currentMst_);
    const mstlab::EdgeFailureResult result = engine.analyzeEdgeFailure(edgeId);

    appendLog(QString::fromUtf8("=== 单边故障：") + edgeText(edgeId) +
              QString::fromUtf8(" ==="));
    appendLog(QString::fromStdString(result.message));
    if (result.connectedAfterFailure) {
        appendLog(QString::fromUtf8("故障后的 MST 权值：%1").arg(result.totalWeight));
    }

    canvas_->clearHighlights();
    canvas_->setFailedEdge(edgeId);
    if (result.connectedAfterFailure) {
        canvas_->setAcceptedEdges(result.mstEdgeIds);
    }
    statusLabel_->setText(QString::fromUtf8("单边故障分析完成。"));
}

void MainWindow::analyzeVertexFailure() {
    const int vertexId = vertexCombo_->currentData().toInt();
    if (vertexId < 0) {
        appendLog(QString::fromUtf8("当前没有可用的顶点。"));
        return;
    }

    stopPlaybackForAnalysis();
    if (!currentMstValid_ || !currentMst_.connected) {
        appendLog(QString::fromUtf8("当前图不连通，无法基于有效 MST 分析单点故障。"));
        return;
    }
    const mstlab::DynamicMSTEngine engine(graph_, currentMst_);
    const mstlab::VertexFailureResult result =
        engine.analyzeVertexFailure(vertexId);

    appendLog(QString::fromUtf8("=== 单点故障：顶点 %1 ===").arg(vertexId));
    appendLog(QString::fromStdString(result.message));

    if (!result.connectedAfterFailure) {
        std::map<int, QStringList> groups;
        for (std::size_t i = 0; i < result.componentIds.size(); ++i) {
            groups[result.componentIds[i]].append(
                QString::number(result.newToOldVertex[i]));
        }
        for (const auto& entry : groups) {
            appendLog(
                QString::fromUtf8("  连通分量：{ %1 }")
                    .arg(entry.second.join(QString::fromUtf8(", "))));
        }
    }
    if (result.mstExists) {
        appendLog(QString::fromUtf8("剩余图的 MST 权值：%1")
                      .arg(result.mst.totalWeight));
    }

    canvas_->clearHighlights();
    canvas_->setFailedVertex(vertexId);
    if (result.connectedAfterFailure) {
        canvas_->setAcceptedEdges(result.mst.edgeIds);
    }
    statusLabel_->setText(QString::fromUtf8("单点故障分析完成。"));
}

void MainWindow::clearAnalysisHighlights() {
    stopPlaybackForAnalysis();
    canvas_->clearHighlights();
    statusLabel_->setText(QString::fromUtf8("已清除分析高亮。"));
    appendLog(QString::fromUtf8("已清除分析高亮。"));
}

void MainWindow::runBenchmark() {
    stopPlaybackForAnalysis();
    canvas_->clearHighlights();
    benchmarkLog_->clear();
    benchmarkLog_->append(QString::fromUtf8(
        "单位：毫秒；每个规模重复 5 次，取中位数。"));
    benchmarkLog_->append(QString::fromUtf8(
        "算法：HeapPrim（堆优化）、DensePrim（邻接矩阵朴素版）、Kruskal。\n"));

    QApplication::setOverrideCursor(Qt::WaitCursor);
    try {
        const std::vector<int> sizes = {80, 160, 240};
        for (int densityIndex = 0; densityIndex < 2; ++densityIndex) {
            const bool dense = densityIndex == 1;
            benchmarkLog_->append(
                dense ? QString::fromUtf8("--- 稠密图 ---")
                      : QString::fromUtf8("--- 稀疏图 ---"));
            for (int n : sizes) {
                const int m = dense ? n * (n - 1) / 4 : 3 * n;
                const unsigned seed =
                    20261228u + static_cast<unsigned>(n) +
                    static_cast<unsigned>(densityIndex * 1000);
                const mstlab::Graph graph =
                    mstlab::generateRandomConnectedGraph(n, m, seed, 1, 1000);

                std::vector<double> primTimes;
                std::vector<double> densePrimTimes;
                std::vector<double> kruskalTimes;
                bool weightsAgree = true;
                long long weight = 0;
                for (int repeat = 0; repeat < 5; ++repeat) {
                    const mstlab::MSTResult primResult =
                        mstlab::HeapPrimSolver().solve(graph, false);
                    const mstlab::MSTResult densePrimResult =
                        mstlab::DensePrimSolver().solve(graph, false);
                    const mstlab::MSTResult kruskalResult =
                        mstlab::KruskalSolver().solve(graph, false);
                    if (!primResult.connected || !densePrimResult.connected ||
                        !kruskalResult.connected ||
                        primResult.totalWeight != kruskalResult.totalWeight ||
                        densePrimResult.totalWeight != kruskalResult.totalWeight) {
                        weightsAgree = false;
                    }
                    weight = kruskalResult.totalWeight;
                    primTimes.push_back(primResult.elapsedMs);
                    densePrimTimes.push_back(densePrimResult.elapsedMs);
                    kruskalTimes.push_back(kruskalResult.elapsedMs);
                }

                benchmarkLog_->append(
                    QString::fromUtf8("n=%1  m=%2").arg(n).arg(m));
                benchmarkLog_->append(
                    QString::fromUtf8("  Heap %1 ms | Dense %2 ms")
                        .arg(QString::number(median(primTimes), 'f', 4))
                        .arg(QString::number(median(densePrimTimes), 'f', 4)));
                benchmarkLog_->append(
                    QString::fromUtf8("  Kruskal %1 ms | MST %2 | %3")
                        .arg(QString::number(median(kruskalTimes), 'f', 4))
                        .arg(weight)
                        .arg(weightsAgree ? QString::fromUtf8("权值一致")
                                          : QString::fromUtf8("权值不一致")));
                benchmarkLog_->append(QString());
            }
            benchmarkLog_->append(QString());
        }
        statusLabel_->setText(QString::fromUtf8("性能实验完成。"));
    } catch (const std::exception& exception) {
        benchmarkLog_->append(
            QString::fromUtf8("实验失败：") + QString::fromUtf8(exception.what()));
    }
    QApplication::restoreOverrideCursor();
    benchmarkLog_->moveCursor(QTextCursor::End);
}

void MainWindow::appendLog(const QString& text) {
    log_->append(text);
    log_->moveCursor(QTextCursor::End);
}

QString MainWindow::edgeText(int edgeId) const {
    const std::optional<mstlab::Graph::Edge> edge = graph_.findEdge(edgeId);
    if (!edge.has_value()) {
        return QString::fromUtf8("无效边 %1").arg(edgeId);
    }
    return QString::fromUtf8("边 %1（%2 - %3，w=%4）")
        .arg(edge->id)
        .arg(edge->u)
        .arg(edge->v)
        .arg(edge->weight);
}

QString MainWindow::edgeListText(const std::vector<int>& edgeIds) const {
    if (edgeIds.empty()) {
        return QString::fromUtf8("[]");
    }
    QStringList parts;
    for (int edgeId : edgeIds) {
        parts.append(edgeText(edgeId));
    }
    return QString::fromUtf8("[") + parts.join(QString::fromUtf8("；")) +
           QString::fromUtf8("]");
}
