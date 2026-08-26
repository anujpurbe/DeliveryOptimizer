#ifndef DELIVERYPLANNERWINDOW_H
#define DELIVERYPLANNERWINDOW_H

#include <QMainWindow>
#include <QCheckBox>
#include <QTextEdit>
#include <QTextBrowser>
#include <QPushButton>
#include <QLabel>
#include <QVector>
#include <QComboBox>
#include <QTimer>
#include <QTabWidget>
#include <QProgressBar>
#include <vector>
#include <string>
#include "DeliveryData.h"
#include "DijkstraVisualizer.h"
#include "Visualization.h"

class DeliveryMapView;

class DeliveryPlannerWindow : public QMainWindow
{
    Q_OBJECT
public:
    DeliveryPlannerWindow(QWidget *parent = nullptr);

private slots:
    void optimizeRoutes();
    void onVisualizeToggled(bool checked);
    void onSelectionToggled(bool checked);
    void onResetAll();
    void onPlay();
    void onPause();
    void onNextStep();
    void onRestart();
    void onSpeedChanged(int index);
    void advanceVisualizationStep();
    void onRouteClicked(int routeIndex);
    void onSelectAllToggled(bool checked);
    void onShowIntermediateToggled(bool checked);
    void onSortChanged(int index);
    void onPrevPage();
    void onNextPage();

private:
    void initializeNodes();
    void drawDeliveryMap();
    void refreshOptimizeMap();
    QVector<int> selectedDeliveryPointIds();
    void displayVisualizationStep(int stepIndex);
    void showOptimizingState();
    void showFinalResults();
    void setStatusText(const QString &text, const QString &color);
    QString buildAlgorithmExplainer();
    QString buildDSAInsights();
    QString buildDataDisclosure();
    QWidget *buildLegendWidget();
    QWidget *buildSummaryCardsWidget();
    void refreshSummaryCards();
    void refreshResultsPage();
    void updatePageButtons();

    // UI - Tabs
    QTabWidget *leftTabs;

    // UI - Config panel
    QLabel *warehouseLabel;
    QVector<QCheckBox *> deliveryCheckboxes;
    QCheckBox *selectAllCheck;
    QPushButton *optimizeBtn;
    QPushButton *resetBtn;
    QCheckBox *visualizeCheck;
    QCheckBox *showIntermediateCheck;

    // UI - Playback controls (Results tab)
    QPushButton *playBtn;
    QPushButton *pauseBtn;
    QPushButton *nextBtn;
    QPushButton *restartBtn;
    QComboBox *speedCombo;

    // UI - Algorithm State (Results tab)
    QLabel *stepValueLabel;
    QProgressBar *vizProgressBar;
    QLabel *currentNodeLabel;
    QLabel *checkingNodeLabel;
    QLabel *bestTimeLabel;
    QLabel *candidateTimeLabel;
    QLabel *statusLabel;

    // UI - Results tab
    DeliveryMapView *vizView;      // Dijkstra animation graph
    QWidget *legendBar;            // legend strip below the graph
    QTextEdit *routeDetails;

    // UI - Summary cards (Results tab)
    QWidget *summaryCardsWidget;
    QLabel *summaryRoutesValue;
    QLabel *summaryFastestValue;
    QLabel *summaryTotalDistValue;
    QLabel *summaryTotalTimeValue;

    // UI - Route details pagination
    QComboBox *sortCombo;
    QPushButton *prevPageBtn;
    QPushButton *nextPageBtn;
    QLabel *pageLabel;
    int currentPage;
    int routesPerPage;

    // UI - Learn tab (single continuous document)
    QTextBrowser *learnContent;

    // Map (Optimize tab: clean road network)
    DeliveryMapView *mapView;

    // Data
    std::vector<Node> nodes;
    std::vector<std::vector<Edge>> graph;

    // Visualization state
    QTimer *vizTimer;
    int currentVizStep;
    int totalVizSteps;
    bool isVisualizing;
    std::vector<struct DijkstraStep> vizSteps;
    std::vector<DeliveryResult> lastResults;

    // Actual algorithm outputs from the latest optimization run
    std::vector<double> lastMinTravelTimes;
    std::vector<int> lastSelectedIds;

    // Sorted results for pagination
    std::vector<DeliveryResult> sortedResults;
    int sortByIndex;  // 0=fastest first, 1=slowest first, 2=alphabetical

    int getSpeedMs() const;
};

#endif // DELIVERYPLANNERWINDOW_H
