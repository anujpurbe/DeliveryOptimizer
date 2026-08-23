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
    void onPlay();
    void onPause();
    void onNextStep();
    void onRestart();
    void onSpeedChanged(int index);
    void advanceVisualizationStep();
    void onRouteClicked(int routeIndex);

private:
    void initializeNodes();
    void drawDeliveryMap();
    QVector<int> selectedDeliveryPointIds();
    void displayVisualizationStep(int stepIndex);
    void showOptimizingState();
    void showFinalResults();
    void setStatusText(const QString &text, const QString &color);
    QString buildAlgorithmExplainer();
    QString buildDSAInsights();
    QString buildDataDisclosure();

    // UI - Tabs
    QTabWidget *leftTabs;

    // UI - Config panel
    QLabel *warehouseLabel;
    QVector<QCheckBox *> deliveryCheckboxes;
    QPushButton *optimizeBtn;
    QCheckBox *visualizeCheck;

    // UI - Playback controls
    QWidget *playbackGroup;
    QPushButton *playBtn;
    QPushButton *pauseBtn;
    QPushButton *nextBtn;
    QPushButton *restartBtn;
    QComboBox *speedCombo;

    // UI - Algorithm State
    QWidget *algoStateGroup;
    QLabel *stepValueLabel;
    QProgressBar *vizProgressBar;
    QLabel *currentNodeLabel;
    QLabel *checkingNodeLabel;
    QLabel *bestTimeLabel;
    QLabel *candidateTimeLabel;
    QLabel *statusLabel;

    // UI - Results tab
    QTextEdit *routeDetails;

    // UI - Learn tab (single continuous document)
    QTextBrowser *learnContent;

    // Map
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

    int getSpeedMs() const;
};

#endif // DELIVERYPLANNERWINDOW_H
