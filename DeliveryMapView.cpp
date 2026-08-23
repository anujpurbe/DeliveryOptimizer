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
        return QColor(0x3B82F6);
    case NodeType::Junction:
        return QColor(0x94A3B8);
    case NodeType::DeliveryPoint:
        return QColor(0xF59E0B);
    default:
        return QColor(0x64748B);
    }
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

            // Distance/time label near midpoint, nudged perpendicular to the
            // road (alternating side) so stacked edges separate in practice.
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
            addLabel(scene(), fmtEdge(edge.travelTimeMinutes) + "m",
                        mx + ox, my + oy, Theme::labelDistance(), 10, true);
        }
    }

    // ── Nodes ──
    for (const auto &node : nodes)
    {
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
            scene()->addEllipse(node.x - 7, node.y - 7, 14, 14,
                                QPen(color, 2), QBrush(color));
            addLabel(scene(), QString::fromStdString(node.name),
                        node.x, node.y + 12, Theme::labelDelivery(), 13, true);
        }
        else
        {
            scene()->addEllipse(node.x - 4, node.y - 4, 8, 8,
                                QPen(color, 1), QBrush(QColor(0x475569)));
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
    drawLegend();
    fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}

void DeliveryMapView::drawLegend()
{
    double lx = 12, ly = 548;
    double lineH = 19;

    // Translucent panel behind the whole legend block keeps it clearly
    // separated from the graph without a heavy opaque box.
    double panelW = 196, panelH = lineH * 6 + 14;
    QPainterPath panel;
    panel.addRoundedRect(lx - 8, ly - 8, panelW, panelH, 8, 8);
    scene()->addPath(panel, QPen(QColor(0x334155), 1), QBrush(Theme::legendPanel()));

    auto addLegendItem = [&](double y, const QString &label,
                             QColor symColor, bool isLine)
    {
        if (isLine)
        {
            scene()->addLine(lx, y + 6, lx + 22, y + 6,
                             QPen(symColor, 4, Qt::SolidLine, Qt::RoundCap));
        }
        else
        {
            scene()->addEllipse(lx + 3, y, 13, 13,
                                QPen(symColor, 2), QBrush(symColor));
        }
        // Legend swatches use the exact colors drawn by the graph; label text
        // is bright and high-contrast against the dark canvas.
        auto *txt = new QGraphicsSimpleTextItem(label);
        QFont f("Arial");
        f.setPixelSize(12);
        f.setBold(true);
        txt->setFont(f);
        txt->setBrush(QColor(0xF8FAFC));
        txt->setPos(lx + 30, y);
        scene()->addItem(txt);
    };

    addLegendItem(ly, "Current Node", Theme::nodeCurrent(), false);
    addLegendItem(ly + lineH, "Checking Node", Theme::nodeChecking(), false);
    addLegendItem(ly + lineH * 2, "Visited", Theme::nodeVisitedRing(), false);
    addLegendItem(ly + lineH * 3, "Relaxed Edge", Theme::edgeRelaxed(), true);
    addLegendItem(ly + lineH * 4, "Final Route", Theme::edgeFinal(), true);

    auto *cap = new QGraphicsSimpleTextItem("Optimization: Minimum Travel Time");
    QFont cf("Arial");
    cf.setPixelSize(11);
    cf.setBold(true);
    cap->setFont(cf);
    cap->setBrush(Theme::labelWarehouse());
    cap->setPos(lx, ly + lineH * 5 + 6);
    scene()->addItem(cap);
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
            addLabel(scene(), fmtEdge(edge.travelTimeMinutes) + "m",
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
                                    QPen(Theme::nodeVisitedRing(), 1), QBrush(QColor(0x475569)));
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
                                    QPen(color, 1), QBrush(QColor(0x475569)));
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
                timeText = fmtEdge(state.minTravelTimes[i]) + "m";
                timeColor = state.visitedNodes.count(i)
                                ? QColor(0xF1F5F9)
                                : QColor(0xFFFFFF);
            }
            addLabel(scene(), timeText, x, y - 26, timeColor, 11, true);
        }
    }

    drawLegend();
    fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}

void DeliveryMapView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    fitInView(scene()->sceneRect(), Qt::KeepAspectRatio);
}
