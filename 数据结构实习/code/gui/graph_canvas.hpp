#pragma once

#include "graph.hpp"

#include <QPointF>
#include <QWidget>

#include <set>
#include <vector>

class GraphCanvas : public QWidget {
public:
    explicit GraphCanvas(QWidget* parent = nullptr);

    void setGraph(const mstlab::Graph& graph);
    void clearHighlights();

    void setAcceptedEdges(const std::vector<int>& edgeIds);
    void setRejectedEdges(const std::vector<int>& edgeIds);
    void setSelectedVertices(const std::vector<int>& vertexIds);
    void setBridgeEdges(const std::vector<int>& edgeIds);
    void setCutVertices(const std::vector<int>& vertexIds);

    void setCurrentEdge(int edgeId);
    void setCurrentVertex(int vertex);
    void setFailedEdge(int edgeId);
    void setFailedVertex(int vertex);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    mstlab::Graph graph_;
    std::vector<QPointF> positions_;

    std::set<int> acceptedEdges_;
    std::set<int> rejectedEdges_;
    std::set<int> selectedVertices_;
    std::set<int> bridgeEdges_;
    std::set<int> cutVertices_;

    int currentEdge_ = -1;
    int currentVertex_ = -1;
    int failedEdge_ = -1;
    int failedVertex_ = -1;

    void layout();
};
