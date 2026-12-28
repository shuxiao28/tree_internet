#include "graph_canvas.hpp"

#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QString>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kMinimumRadius = 55.0;

}  // namespace

GraphCanvas::GraphCanvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(420, 360);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

QSize GraphCanvas::sizeHint() const {
    return QSize(760, 620);
}

void GraphCanvas::setGraph(const mstlab::Graph& graph) {
    graph_ = graph;
    clearHighlights();
    layout();
    update();
}

void GraphCanvas::clearHighlights() {
    acceptedEdges_.clear();
    rejectedEdges_.clear();
    selectedVertices_.clear();
    bridgeEdges_.clear();
    cutVertices_.clear();
    currentEdge_ = -1;
    currentVertex_ = -1;
    failedEdge_ = -1;
    failedVertex_ = -1;
    update();
}

void GraphCanvas::setAcceptedEdges(const std::vector<int>& edgeIds) {
    acceptedEdges_.clear();
    acceptedEdges_.insert(edgeIds.begin(), edgeIds.end());
    update();
}

void GraphCanvas::setRejectedEdges(const std::vector<int>& edgeIds) {
    rejectedEdges_.clear();
    rejectedEdges_.insert(edgeIds.begin(), edgeIds.end());
    update();
}

void GraphCanvas::setSelectedVertices(const std::vector<int>& vertexIds) {
    selectedVertices_.clear();
    selectedVertices_.insert(vertexIds.begin(), vertexIds.end());
    update();
}

void GraphCanvas::setBridgeEdges(const std::vector<int>& edgeIds) {
    bridgeEdges_.clear();
    bridgeEdges_.insert(edgeIds.begin(), edgeIds.end());
    update();
}

void GraphCanvas::setCutVertices(const std::vector<int>& vertexIds) {
    cutVertices_.clear();
    cutVertices_.insert(vertexIds.begin(), vertexIds.end());
    update();
}

void GraphCanvas::setCurrentEdge(int edgeId) {
    currentEdge_ = edgeId;
    update();
}

void GraphCanvas::setCurrentVertex(int vertex) {
    currentVertex_ = vertex;
    update();
}

void GraphCanvas::setFailedEdge(int edgeId) {
    failedEdge_ = edgeId;
    update();
}

void GraphCanvas::setFailedVertex(int vertex) {
    failedVertex_ = vertex;
    update();
}

void GraphCanvas::resizeEvent(QResizeEvent* event) {
    layout();
    QWidget::resizeEvent(event);
}

void GraphCanvas::layout() {
    positions_.assign(static_cast<std::size_t>(graph_.vertexCount()), QPointF());
    const int n = graph_.vertexCount();
    if (n == 0) {
        return;
    }

    const qreal width = static_cast<qreal>(this->width());
    const qreal height = static_cast<qreal>(this->height());
    const qreal margin = 54.0;

    if (graph_.hasVertexPositions()) {
        const std::vector<mstlab::Graph::VertexPosition>& raw =
            graph_.vertexPositions();
        double minX = raw[0].x;
        double maxX = raw[0].x;
        double minY = raw[0].y;
        double maxY = raw[0].y;
        for (const auto& position : raw) {
            minX = std::min(minX, position.x);
            maxX = std::max(maxX, position.x);
            minY = std::min(minY, position.y);
            maxY = std::max(maxY, position.y);
        }

        const double spanX = maxX - minX;
        const double spanY = maxY - minY;
        if (spanX < 1e-9 && spanY < 1e-9) {
            for (int i = 0; i < n; ++i) {
                positions_[i] = QPointF(width / 2.0, height / 2.0);
            }
            return;
        }

        const qreal usableWidth = std::max(60.0, width - 2.0 * margin);
        const qreal usableHeight = std::max(60.0, height - 2.0 * margin);
        const double scaleX = spanX < 1e-9
                                  ? 1.0
                                  : usableWidth / spanX;
        const double scaleY = spanY < 1e-9
                                  ? 1.0
                                  : usableHeight / spanY;
        const double scale = std::min(scaleX, scaleY);
        const qreal offsetX =
            (width - static_cast<qreal>(spanX * scale)) / 2.0;
        const qreal offsetY =
            (height - static_cast<qreal>(spanY * scale)) / 2.0;
        for (int i = 0; i < n; ++i) {
            positions_[i] = QPointF(
                static_cast<qreal>(offsetX + (raw[i].x - minX) * scale),
                static_cast<qreal>(height - offsetY -
                                   (raw[i].y - minY) * scale));
        }
        return;
    }

    const qreal radius = std::max(
        kMinimumRadius, std::min(width, height) / 2.0 - margin);
    for (int i = 0; i < n; ++i) {
        if (n == 1) {
            positions_[0] = QPointF(width / 2.0, height / 2.0);
            break;
        }
        const double angle = -kPi / 2.0 + 2.0 * kPi * static_cast<double>(i) /
                                             static_cast<double>(n);
        positions_[i] = QPointF(
            width / 2.0 + radius * std::cos(angle),
            height / 2.0 + radius * std::sin(angle));
    }
}

void GraphCanvas::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QLinearGradient background(0, 0, width(), height());
    background.setColorAt(0.0, QColor(248, 250, 252));
    background.setColorAt(1.0, QColor(238, 242, 247));
    painter.fillRect(rect(), background);

    if (graph_.vertexCount() == 0) {
        painter.setPen(QColor(100, 116, 139));
        painter.drawText(
            rect(), Qt::AlignCenter,
            QString::fromUtf8("请载入示例图、生成随机图，或打开图文件"));
        return;
    }

    // 按优先级决定边的绘制顺序，让当前边和故障边显示在最上层。
    std::vector<int> order(static_cast<std::size_t>(graph_.edgeCount()));
    std::iota(order.begin(), order.end(), 0);

    auto priority = [&](int edgeId) {
        if (edgeId == failedEdge_) {
            return 5;
        }
        if (edgeId == currentEdge_) {
            return 4;
        }
        if (acceptedEdges_.find(edgeId) != acceptedEdges_.end()) {
            return 3;
        }
        if (rejectedEdges_.find(edgeId) != rejectedEdges_.end()) {
            return 2;
        }
        if (bridgeEdges_.find(edgeId) != bridgeEdges_.end()) {
            return 1;
        }
        return 0;
    };

    std::stable_sort(
        order.begin(), order.end(),
        [&](int a, int b) { return priority(a) < priority(b); });

    for (int index : order) {
        const mstlab::Graph::Edge& edge = graph_.edges()[index];
        // 单点故障模拟中，故障顶点及其关联边视为被移除。
        if (failedVertex_ >= 0 &&
            (edge.u == failedVertex_ || edge.v == failedVertex_)) {
            continue;
        }
        const QPointF start = positions_[static_cast<std::size_t>(edge.u)];
        const QPointF end = positions_[static_cast<std::size_t>(edge.v)];

        QColor color(148, 163, 184);
        qreal penWidth = 2.0;
        Qt::PenStyle style = Qt::SolidLine;

        if (edge.id == failedEdge_) {
            color = QColor(220, 38, 38);
            penWidth = 4.0;
            style = Qt::DashLine;
        } else if (edge.id == currentEdge_) {
            color = QColor(245, 158, 11);
            penWidth = 4.0;
        } else if (acceptedEdges_.find(edge.id) != acceptedEdges_.end()) {
            color = QColor(22, 163, 74);
            penWidth = 3.4;
        } else if (rejectedEdges_.find(edge.id) != rejectedEdges_.end()) {
            color = QColor(239, 68, 68);
            penWidth = 2.2;
            style = Qt::DashLine;
        } else if (bridgeEdges_.find(edge.id) != bridgeEdges_.end()) {
            color = QColor(124, 58, 237);
            penWidth = 3.0;
            style = Qt::DashLine;
        }

        QPen pen(color);
        pen.setWidthF(penWidth);
        pen.setStyle(style);
        painter.setPen(pen);
        painter.drawLine(start, end);
    }

    if (graph_.edgeCount() <= 30 && graph_.vertexCount() <= 24) {
        QFont labelFont = font();
        labelFont.setPointSize(9);
        painter.setFont(labelFont);
        const QFontMetrics metrics(labelFont);
        for (const mstlab::Graph::Edge& edge : graph_.edges()) {
            if (failedVertex_ >= 0 &&
                (edge.u == failedVertex_ || edge.v == failedVertex_)) {
                continue;
            }
            const QPointF middle =
                (positions_[static_cast<std::size_t>(edge.u)] +
                 positions_[static_cast<std::size_t>(edge.v)]) /
                2.0;
            const QString text = QString::number(edge.weight);
            const QRectF textRect(
                middle.x() - metrics.horizontalAdvance(text) / 2.0 - 4.0,
                middle.y() - metrics.height() / 2.0 - 1.0,
                metrics.horizontalAdvance(text) + 8.0,
                metrics.height() + 2.0);
            painter.fillRect(textRect, QColor(248, 250, 252, 225));
            painter.setPen(QColor(71, 85, 105));
            painter.drawText(textRect, Qt::AlignCenter, text);
        }
    }

    const qreal nodeRadius = graph_.vertexCount() <= 12 ? 16.0 : 11.0;
    QFont nodeFont = font();
    nodeFont.setBold(true);
    painter.setFont(nodeFont);

    for (int vertex = 0; vertex < graph_.vertexCount(); ++vertex) {
        const QPointF center = positions_[static_cast<std::size_t>(vertex)];
        const bool selected =
            selectedVertices_.find(vertex) != selectedVertices_.end();
        const bool failed = vertex == failedVertex_;
        const bool active = vertex == currentVertex_;

        QColor fill(255, 255, 255);
        QColor border(51, 65, 85);
        qreal borderWidth = 2.0;
        QColor textColor(30, 41, 59);

        if (failed) {
            fill = QColor(220, 38, 38);
            border = QColor(127, 29, 29);
            textColor = QColor(255, 255, 255);
        } else if (selected) {
            fill = QColor(37, 99, 235);
            border = QColor(30, 64, 175);
            textColor = QColor(255, 255, 255);
        }

        if (active) {
            border = QColor(245, 158, 11);
            borderWidth = 4.0;
        }

        if (cutVertices_.find(vertex) != cutVertices_.end()) {
            QPen cutPen(QColor(217, 119, 6));
            cutPen.setWidthF(2.0);
            cutPen.setStyle(Qt::DashLine);
            painter.setPen(cutPen);
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(center, nodeRadius + 5.0, nodeRadius + 5.0);
        }

        QPen nodePen(border);
        nodePen.setWidthF(borderWidth);
        painter.setPen(nodePen);
        painter.setBrush(fill);
        painter.drawEllipse(center, nodeRadius, nodeRadius);

        painter.setPen(textColor);
        painter.drawText(
            QRectF(
                center.x() - nodeRadius, center.y() - nodeRadius,
                nodeRadius * 2.0, nodeRadius * 2.0),
            Qt::AlignCenter, QString::number(vertex));
    }
}
