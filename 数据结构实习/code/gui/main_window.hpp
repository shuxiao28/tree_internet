#pragma once

#include "animation_playback.hpp"
#include "graph.hpp"
#include "mst.hpp"

#include <QMainWindow>
#include <QString>

#include <vector>

class GraphCanvas;
class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QTextEdit;
class QTimer;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    mstlab::Graph graph_;
    mstlab::MSTResult currentMst_;
    bool currentMstValid_ = false;

    mstlab::AnimationPlayback playback_;
    bool playing_ = false;

    GraphCanvas* canvas_ = nullptr;
    QTimer* timer_ = nullptr;

    QPushButton* primButton_ = nullptr;
    QPushButton* kruskalButton_ = nullptr;
    QPushButton* playButton_ = nullptr;
    QPushButton* stepButton_ = nullptr;
    QPushButton* resetButton_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* graphInfoLabel_ = nullptr;

    QComboBox* edgeCombo_ = nullptr;
    QComboBox* vertexCombo_ = nullptr;
    QTextEdit* benchmarkLog_ = nullptr;

    QTextEdit* log_ = nullptr;

    void setupUi();
    void loadSampleGraph();
    void loadRandomGraph();
    void openGraphFile();
    void saveGraphFile();
    void setGraph(const mstlab::Graph& graph);

    void startAnimation(bool usePrim);
    void togglePlay();
    void stepAnimation();
    void resetAnimation();
    void refreshCanvasFromPlayback();
    void finishAnimation();
    void updateTimerInterval();
    void stopPlaybackForAnalysis();

    void runSecondMST(bool strict);
    void analyzeRedundancy();
    void analyzeEdgeFailure();
    void analyzeVertexFailure();
    void clearAnalysisHighlights();
    void runBenchmark();

    void appendLog(const QString& text);
    QString edgeText(int edgeId) const;
    QString edgeListText(const std::vector<int>& edgeIds) const;
};
