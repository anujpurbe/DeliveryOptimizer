#ifndef DELIVERYMAPVIEW_H
#define DELIVERYMAPVIEW_H

#include <QGraphicsView>
#include <QResizeEvent>
#include <QColor>
#include "DeliveryData.h"
#include <vector>
#include <set>

struct VisualizationState {
    std::set<int> visitedNodes;
    int currentNode = -1;
    int neighborNode = -1;
    int relaxedFrom = -1;
    int relaxedTo = -1;
    std::vector<double> minTravelTimes;
    std::vector<int> finalPath;
    bool isFinalPath = false;
};

class DeliveryMapView : public QGraphicsView
{
    Q_OBJECT
public:
    DeliveryMapView(QWidget *parent = nullptr);

    void drawBaseGraph(const std::vector<Node> &nodes,
                       const std::vector<std::vector<Edge>> &graph);

    void highlightPaths(const std::vector<std::vector<int>> &paths,
                        const std::vector<Node> &nodes);

    void drawVisualizationFrame(const std::vector<Node> &nodes,
                                const std::vector<std::vector<Edge>> &graph,
                                const VisualizationState &state);

    void clearAll();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QColor nodeColor(NodeType type);
    void drawRoadsAndNodes(const std::vector<Node> &nodes,
                           const std::vector<std::vector<Edge>> &graph);
    void drawLegend();
};

#endif // DELIVERYMAPVIEW_H
