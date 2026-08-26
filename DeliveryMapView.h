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

    // Clean-map mode hides per-edge travel-time labels (Results/Dijkstra mode
    // shows them). Defaults to true.
    void setEdgeLabelsVisible(bool visible);
    bool edgeLabelsVisible() const { return showEdgeLabels_; }

    // Hide/show intermediate junction nodes and their labels.
    void setShowIntermediateNodes(bool show);
    bool showIntermediateNodes() const { return showIntermediateNodes_; }

    // Delivery points drawn with an amber selection ring on the clean map.
    void setSelectedNodes(const std::set<int> &ids);

    // Apply ~92% scale padding to scene rect (Optimize map only).
    void setApplyScalePadding(bool on);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QColor nodeColor(NodeType type);
    void drawRoadsAndNodes(const std::vector<Node> &nodes,
                           const std::vector<std::vector<Edge>> &graph);
    void drawInMapLegend();

    bool showEdgeLabels_ = true;
    bool showIntermediateNodes_ = true;
    bool applyScalePadding_ = false;
    std::set<int> selectedIds_;
};

#endif // DELIVERYMAPVIEW_H
