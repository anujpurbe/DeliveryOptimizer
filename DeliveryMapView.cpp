#include "DeliveryMapView.h"
#include "Theme.h"
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsTextItem>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsRectItem>
#include <QPainterPath>
#include <QFont>
#include <QPen>
#include <QBrush>
#include <QColor>
#include <QResizeEvent>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

using namespace std;

static QString fmtEdge(double v)
{
    ostringstream oss;
    oss << fixed << setprecision(1) << v;
    return QString::fromStdString(oss.str());
}

// Bright text on a very subtle translucent dark pill. NOTE: QGraphicsSimple-
// TextItem's pen outlines glyphs, which swallows small font sizes entirely
// (measured ~1.1:1 contrast) — never set an outline pen here; the pill does
// the separation work instead.
static QGraphicsSimpleTextItem *addLabel(QGraphicsScene *scene,
                                         const QString &text,
                                         double centerX, double topY,
                                         const QColor &color,
                                         int pixelSize, bool bold)
{
    auto *t = new QGraphicsSimpleTextItem(text);
    QFont f("Arial");
    f.setPixelSize(pixelSize);
    f.setBold(bold);
    t->setFont(f);
    t->setBrush(color);

    QRectF b = t->boundingRect();

    QPainterPath pill;
    pill.addRoundedRect(centerX - b.width() / 2.0 - 3.0, topY - 1.0,
                        b.width() + 6.0, b.height() + 2.0, 4, 4);
    auto *bg = scene->addPath(pill, QPen(Qt::NoPen), QBrush(Theme::labelBackdrop()));
    // Pill must sit ABOVE edges/routes (z 0) so they can't paint over it,
    // but below its own text.
    bg->setZValue(1.0);

    t->setZValue(2.0);
    t->setPos(centerX - b.width() / 2.0, topY);
    scene->addItem(t);
    return t;
}

DeliveryMapView::DeliveryMapView(QWidget *parent) : QGraphicsView(parent)
{
    setScene(new QGraphicsScene(this));
    setBackgroundBrush(Theme::bgGraph());
    setRenderHint(QPainter::Antialiasing);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMinimumSize(800, 600);
}

QColor DeliveryMapView::nodeColor(NodeType type)
{
    switch (type)
    {
    case NodeType::Warehouse:
        return Theme::nodeCurrent();
    case NodeType::Junction:
        return Theme::nodeVisitedRing();
    case NodeType::DeliveryPoint:
        return Theme::nodeChecking();
    default:
        return QColor(0x64748B);
    }
}

void DeliveryMapView::setEdgeLabelsVisible(bool visible)
{
    showEdgeLabels_ = visible;
}

void DeliveryMapView::setShowIntermediateNodes(bool show)
{
    showIntermediateNodes_ = show;
}

void DeliveryMapView::setApplyScalePadding(bool on)
{
    applyScalePadding_ = on;
}

void DeliveryMapView::setSelectedNodes(const std::set<int> &ids)
{
    selectedIds_ = ids;
}

void DeliveryMapView::clearAll()
{
    scene()->clear();
}

void DeliveryMapView::drawRoadsAndNodes(const vector<Node> &nodes,
                                        const vector<vector<Edge>> &graph)
{
    // ── Roads: visible but subdued, so routes/states stand out ──
    int edgeIdx = 0;
    for (int i = 0; i < (int)nodes.size(); i++)
    {
        for (const Edge &edge : graph[i])
        {
            if (i >= edge.destination)
                continue;
            ++edgeIdx;

            double x1 = nodes[i].x, y1 = nodes[i].y;
            double x2 = nodes[edge.destination].x, y2 = nodes[edge.destination].y;
            scene()->addLine(x1, y1, x2, y2,
                             QPen(Theme::edgeNormal(), 2, Qt::SolidLine, Qt::RoundCap));

            // Travel-time label near midpoint (Dijkstra view only; the clean
            // Optimize map stays label-free), nudged perpendicular to the road
            // (alternating side) so stacked edges separate in practice.
            if (!showEdgeLabels_)
                continue;
            double mx = (x1 + x2) / 2.0;
            double my = (y1 + y2) / 2.0;
            double dx = x2 - x1, dy = y2 - y1;
            double len = std::sqrt(dx * dx + dy * dy);
            double ox = 0, oy = -14;
            if (len > 1e-6)
            {
                double off = (edgeIdx % 2 == 0) ? 9.0 : -9.0;
                ox = (-dy / len) * off;
                oy = (dx / len) * off - 7.0;
            }
            addLabel(scene(), fmtEdge(edge.travelTimeMinutes) + " min",
                        mx + ox, my + oy, Theme::labelDistance(), 10, true);
        }
    }

    // ── Nodes ──
    for (const auto &node : nodes)
    {
        // Hide intermediate junction nodes and their labels when toggle is off.
        // Warehouse and delivery points remain visible.
        if (!showIntermediateNodes_ && node.type == NodeType::Junction)
            continue;

        QColor color = nodeColor(node.type);

        if (node.type == NodeType::Warehouse)
        {
            scene()->addRect(node.x - 8, node.y - 8, 16, 16,
                             QPen(color, 2), QBrush(color));
            addLabel(scene(), QString::fromStdString(node.name),
                        node.x, node.y + 12, Theme::labelWarehouse(), 13, true);
        }
        else if (node.type == NodeType::DeliveryPoint)
        {
            // Selected destinations get an amber ring so the user can see
            // exactly which stops will be optimized before running Dijkstra.
            if (selectedIds_.count(node.id))
            {
                scene()->addEllipse(node.x - 12, node.y - 12, 24, 24,
                                    QPen(QColor(0xFBBF24), 2, Qt::DashLine),
                                    QBrush(Qt::transparent));
            }
            scene()->addEllipse(node.x - 7, node.y - 7, 14, 14,
                                QPen(color, 2), QBrush(color));
            addLabel(scene(), QString::fromStdString(node.name),
                        node.x, node.y + 12, Theme::labelDelivery(), 13, true);
        }
        else
        {
            scene()->addEllipse(node.x - 4, node.y - 4, 8, 8,
                                QPen(color, 1), QBrush(Theme::nodeVisitedFill()));
            addLabel(scene(), QString::fromStdString(node.name),
                        node.x, node.y + 7, Theme::labelJunction(), 10, true);
        }
    }
}

void DeliveryMapView::drawBaseGraph(const vector<Node> &nodes,
                                    const vector<vector<Edge>> &graph)
{
    clearAll();
    drawRoadsAndNodes(nodes, graph);
    drawInMapLegend();

    QRectF sr = scene()->sceneRect();
    if (applyScalePadding_ && !sr.isEmpty())
    {
        double padX = sr.width() * 0.044;
        double padY = sr.height() * 0.044;
        sr.adjust(-padX, -padY, padX, padY);
    }
    fitInView(sr, Qt::KeepAspectRatio);
}

void DeliveryMapView::highlightPaths(const vector<vector<int>> &paths,
                                     const vector<Node> &nodes)
{
    QColor routeColors[] = {
        QColor(0x10B981), QColor(0x06B6D4), QColor(0x8B5CF6), QColor(0xF59E0B),
        QColor(0xEF4444), QColor(0xEC4899), QColor(0x14B8A6), QColor(0xF97316)
    };

    for (size_t r = 0; r < paths.size(); r++)
    {
        const auto &path = paths[r];
        QColor color = routeColors[r % 8];

        for (size_t i = 0; i + 1 < path.size(); i++)
        {
            double x1 = nodes[path[i]].x, y1 = nodes[path[i]].y;
            double x2 = nodes[path[i + 1]].x, y2 = nodes[path[i + 1]].y;

            for (int glow = 14; glow > 4; glow -= 2)
            {
                QColor glowColor = color;
                glowColor.setAlpha(50);
                scene()->addLine(x1, y1, x2, y2,
                                 QPen(glowColor, glow, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            }
            scene()->addLine(x1, y1, x2, y2,
                             QPen(color, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        }

        for (size_t i = 0; i < path.size(); i++)
        {
            double x = nodes[path[i]].x, y = nodes[path[i]].y;
            scene()->addEllipse(x - 10, y - 10, 20, 20,
                                QPen(QColor(color.red(), color.green(), color.blue(), 70), 2),
                                QBrush(QColor(color.red(), color.green(), color.blue(), 15)));
            scene()->addEllipse(x - 6, y - 6, 12, 12,
                                QPen(color, 3), QBrush(Qt::transparent));
            if (i == 0 || i == path.size() - 1)
            {
                scene()->addEllipse(x - 14, y - 14, 28, 28,
                                    QPen(color, 2, Qt::DotLine), QBrush(Qt::transparent));
                scene()->addEllipse(x - 3, y - 3, 6, 6,
                                    QPen(Qt::transparent), QBrush(color));
            }
        }
    }
}

void DeliveryMapView::drawInMapLegend()
{
    double baseY = 580;
    double baseX = 20;

    // Legend background
    QPainterPath bg;
    bg.addRoundedRect(baseX - 8, baseY - 8, 630, 36, 5, 5);
    auto *bgItem = scene()->addPath(bg, QPen(Qt::NoPen), QBrush(Theme::legendPanel()));
    bgItem->setZValue(0.5);

    auto addLegendItem = [&](double &x, const QString &label, const QColor &color, bool isLine)
    {
        if (isLine)
        {
            scene()->addLine(x, baseY + 10, x + 24, baseY + 10,
                             QPen(color, 5, Qt::SolidLine, Qt::RoundCap));
        }
        else
        {
            scene()->addEllipse(x, baseY + 1, 16, 16,
                                QPen(color, 3), QBrush(color));
        }
        auto *t = new QGraphicsSimpleTextItem(label);
        QFont f("Arial");
        f.setPixelSize(12);
        f.setBold(true);
        t->setFont(f);
        t->setBrush(QColor(0xF1F5F9));
        t->setPos(x + (isLine ? 30 : 22), baseY + 2);
        t->setZValue(1.0);
        scene()->addItem(t);
        x += (isLine ? 105 : 98);
    };

    double x = baseX + 5;
    addLegendItem(x, "Current", Theme::nodeCurrent(), false);
    addLegendItem(x, "Checking", Theme::nodeChecking(), false);
    addLegendItem(x, "Visited", Theme::nodeVisitedRing(), false);
    addLegendItem(x, "Relaxed", Theme::edgeRelaxed(), true);
    addLegendItem(x, "Final Route", Theme::edgeFinal(), true);
}

void DeliveryMapView::drawVisualizationFrame(const vector<Node> &nodes,
                                             const vector<vector<Edge>> &graph,
                                             const VisualizationState &state)
{
    clearAll();
    int n = (int)nodes.size();

    // ── Edges ──
    for (int i = 0; i < n; i++)
    {
        for (const Edge &edge : graph[i])
        {
            if (i >= edge.destination)
                continue;

            double x1 = nodes[i].x, y1 = nodes[i].y;
            double x2 = nodes[edge.destination].x, y2 = nodes[edge.destination].y;

            bool isRelaxedEdge = (i == state.relaxedFrom && edge.destination == state.relaxedTo) ||
                                 (edge.destination == state.relaxedFrom && i == state.relaxedTo);

            if (state.isFinalPath)
            {
                bool inPath = false;
                for (size_t p = 0; p + 1 < state.finalPath.size(); p++)
                {
                    if ((state.finalPath[p] == i && state.finalPath[p + 1] == edge.destination) ||
                        (state.finalPath[p] == edge.destination && state.finalPath[p + 1] == i))
                    {
                        inPath = true;
                        break;
                    }
                }
                if (inPath)
                {
                    for (int glow = 10; glow > 3; glow -= 2)
                    {
                        QColor glowColor = Theme::edgeFinal();
                        glowColor.setAlpha(45);
                        scene()->addLine(x1, y1, x2, y2,
                                         QPen(glowColor, glow, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                    }
                    scene()->addLine(x1, y1, x2, y2,
                                     QPen(Theme::edgeFinal(), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                }
                else
                {
                    scene()->addLine(x1, y1, x2, y2,
                                     QPen(Theme::edgeNormal(), 2, Qt::SolidLine, Qt::RoundCap));
                }
            }
            else if (isRelaxedEdge)
            {
                // Active/relaxed edge pops with a soft red glow + bold core.
                for (int glow = 9; glow > 4; glow -= 2)
                {
                    QColor glowColor = Theme::edgeRelaxed();
                    glowColor.setAlpha(55);
                    scene()->addLine(x1, y1, x2, y2,
                                     QPen(glowColor, glow, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                }
                scene()->addLine(x1, y1, x2, y2,
                                 QPen(Theme::edgeRelaxed(), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            }
            else
            {
                scene()->addLine(x1, y1, x2, y2,
                                 QPen(Theme::edgeNormal(), 2, Qt::SolidLine, Qt::RoundCap));
            }

            double mx = (x1 + x2) / 2.0;
            double my = (y1 + y2) / 2.0;
            addLabel(scene(), fmtEdge(edge.travelTimeMinutes) + " min",
                        mx, my - 20, Theme::labelDistance(), 10, true);
        }
    }

    // ── Nodes ──
    for (int i = 0; i < n; i++)
    {
        double x = nodes[i].x, y = nodes[i].y;

        if (state.isFinalPath)
        {
            bool inPath = false;
            for (int pid : state.finalPath)
            {
                if (pid == i) { inPath = true; break; }
            }
            if (inPath)
            {
                scene()->addEllipse(x - 12, y - 12, 24, 24,
                                    QPen(Theme::edgeFinal(), 3), QBrush(Theme::edgeFinal()));
            }
            else
            {
                scene()->addEllipse(x - 4, y - 4, 8, 8,
                                    QPen(Theme::nodeVisitedRing(), 1), QBrush(Theme::nodeVisitedFill()));
            }
            continue;
        }

        if (state.visitedNodes.count(i))
        {
            // Finalized: calm neutral state, clearly distinct from active ones.
            scene()->addEllipse(x - 6, y - 6, 12, 12,
                                QPen(Theme::nodeVisitedRing(), 2), QBrush(Theme::nodeVisitedFill()));
        }
        else if (i == state.currentNode)
        {
            scene()->addEllipse(x - 15, y - 15, 30, 30,
                                QPen(QColor(59, 130, 246, 90), 3),
                                QBrush(Qt::transparent));
            scene()->addEllipse(x - 11, y - 11, 22, 22,
                                QPen(Theme::nodeCurrent(), 3), QBrush(Theme::nodeCurrent()));
        }
        else if (i == state.neighborNode)
        {
            scene()->addEllipse(x - 13, y - 13, 26, 26,
                                QPen(QColor(245, 158, 11, 90), 3),
                                QBrush(Qt::transparent));
            scene()->addEllipse(x - 10, y - 10, 20, 20,
                                QPen(Theme::nodeChecking(), 3), QBrush(Theme::nodeChecking()));
        }
        else
        {
            QColor color = nodeColor(nodes[i].type);
            if (nodes[i].type == NodeType::Warehouse)
                scene()->addRect(x - 8, y - 8, 16, 16, QPen(color, 2), QBrush(color));
            else if (nodes[i].type == NodeType::DeliveryPoint)
                scene()->addEllipse(x - 7, y - 7, 14, 14, QPen(color, 2), QBrush(color));
            else
                scene()->addEllipse(x - 4, y - 4, 8, 8,
                                    QPen(color, 1), QBrush(Theme::nodeVisitedFill()));
        }
    }

    // ── Node labels + best-known travel times (drawn last: stay on top) ──
    for (int i = 0; i < n; i++)
    {
        double x = nodes[i].x, y = nodes[i].y;

        bool onFinalRoute = state.isFinalPath &&
                            std::find(state.finalPath.begin(), state.finalPath.end(), i)
                                != state.finalPath.end();

        QColor nameColor = Theme::labelJunction();
        int nameSize = 10;
        bool nameBold = true;
        if (nodes[i].type == NodeType::DeliveryPoint)
        {
            nameColor = Theme::labelDelivery();
            nameSize = 13;
        }
        else if (nodes[i].type == NodeType::Warehouse)
        {
            nameColor = Theme::labelWarehouse();
            nameSize = 13;
        }
        else if (onFinalRoute)
        {
            nameColor = QColor(0xEFFDF6);
            nameSize = 11;
        }
        addLabel(scene(), QString::fromStdString(nodes[i].name),
                 x, y + (nodes[i].type == NodeType::Junction ? 7 : 13),
                 nameColor, nameSize, nameBold);

        if (!state.isFinalPath && !state.minTravelTimes.empty() &&
            i < (int)state.minTravelTimes.size())
        {
            QString timeText;
            QColor timeColor;
            if (state.minTravelTimes[i] > 1e17)
            {
                timeText = "INF";
                timeColor = Theme::labelInf();
            }
            else
            {
                timeText = fmtEdge(state.minTravelTimes[i]) + " min";
                timeColor = state.visitedNodes.count(i)
                                ? QColor(0xF1F5F9)
                                : QColor(0xFFFFFF);
            }
            addLabel(scene(), timeText, x, y - 26, timeColor, 11, true);
        }
    }

    fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}

void DeliveryMapView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    QRectF sr = scene()->sceneRect();
    if (applyScalePadding_ && !sr.isEmpty())
    {
        double padX = sr.width() * 0.044;
        double padY = sr.height() * 0.044;
        sr.adjust(-padX, -padY, padX, padY);
    }
    fitInView(sr, Qt::KeepAspectRatio);
}
