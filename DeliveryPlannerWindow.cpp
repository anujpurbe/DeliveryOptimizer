#include "DeliveryPlannerWindow.h"
#include "DeliveryMapView.h"
#include "RouteCalculator.h"
#include "DeliveryData.h"
#include "Visualization.h"
#include "DijkstraVisualizer.h"
#include "Theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QGridLayout>
#include <QScrollArea>
#include <QMessageBox>
#include <QProgressBar>
#include <QTextBrowser>
#include <QColor>
#include <QFrame>
#include <algorithm>
#include <climits>
#include <set>

using namespace std;

#define TS(x) Theme::qstr(Theme::x)

static QPushButton *makeAccentButton(const QString &text, const char *accent)
{
    auto *btn = new QPushButton(text);
    QColor base(accent);
    btn->setStyleSheet(
        QString("QPushButton { background-color: %1; color: #FFFFFF;"
                "  border: 1px solid %1; border-radius: 6px;"
                "  padding: 5px 10px; font-weight: bold; font-size: 11px; }"
                "QPushButton:hover { background-color: %2; border-color: %2; }"
                "QPushButton:pressed { background-color: %3; border-color: %3; }"
                "QPushButton:disabled { background-color: %4; color: #64748B;"
                "  border-color: %4; }")
            .arg(accent, base.lighter(115).name(), base.darker(120).name(), TS(BG_ELEV)));
    return btn;
}

static QWidget *makeSummaryCard(const QString &title, QLabel *&valueLabel,
                                 const QString &accentColor)
{
    auto *card = new QWidget;
    card->setStyleSheet(
        QString("QWidget { background-color: %1; border-radius: 8px;"
                " border: 1px solid %2; }")
            .arg(TS(BG_CARD), TS(BORDER_LIGHT)));
    card->setMinimumHeight(90);

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(4);

    auto *titleLbl = new QLabel(title);
    titleLbl->setStyleSheet(
        QString("font-size: 10px; font-weight: bold; color: %1; letter-spacing: 1px; border: none;")
            .arg(TS(TEXT_MUTED)));
    titleLbl->setAlignment(Qt::AlignLeft);
    layout->addWidget(titleLbl);

    valueLabel = new QLabel("—");
    valueLabel->setStyleSheet(
        QString("font-size: 22px; font-weight: bold; color: %1; border: none;")
            .arg(accentColor));
    valueLabel->setAlignment(Qt::AlignLeft);
    layout->addWidget(valueLabel);

    layout->addStretch();
    return card;
}

DeliveryPlannerWindow::DeliveryPlannerWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Shortest-Route Delivery Optimizer");
    setMinimumSize(1400, 900);

    auto *centralWidget = new QWidget;
    setCentralWidget(centralWidget);

    auto *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    initializeNodes();

    // ═══════════════════════════════════════════
    // LEFT PANEL: Route Configuration (compact sidebar)
    // ═══════════════════════════════════════════
    auto *leftPanel = new QWidget;
    leftPanel->setFixedWidth(280);
    leftPanel->setStyleSheet(
        QString("QWidget { background-color: %1; border-right: 1px solid %2; }")
            .arg(TS(BG_SIDEBAR), TS(BORDER_LIGHT)));

    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(16, 16, 16, 16);
    leftLayout->setSpacing(12);

    // Header
    auto *headerLbl = new QLabel("DELIVERY ROUTES");
    headerLbl->setStyleSheet(
        QString("font-size: 11px; font-weight: bold; color: %1; letter-spacing: 1.5px;")
            .arg(TS(TEXT_MUTED)));
    leftLayout->addWidget(headerLbl);

    // Warehouse info
    warehouseLabel = new QLabel(QString::fromStdString(nodes[0].name));
    warehouseLabel->setStyleSheet(
        QString("font-size: 14px; font-weight: bold; color: %1; padding: 4px 0;")
            .arg(TS(TEXT)));
    leftLayout->addWidget(warehouseLabel);

    auto *whNote = new QLabel("Source warehouse");
    whNote->setStyleSheet(
        QString("font-size: 11px; color: %1; margin-bottom: 4px;")
            .arg(TS(TEXT_MUTED)));
    leftLayout->addWidget(whNote);

    // Separator
    auto *sep1 = new QFrame;
    sep1->setFrameShape(QFrame::HLine);
    sep1->setStyleSheet(QString("color: %1;").arg(TS(BORDER_LIGHT)));
    leftLayout->addWidget(sep1);

    // Select All checkbox
    selectAllCheck = new QCheckBox("Select All Destinations");
    selectAllCheck->setStyleSheet(
        QString("font-size: 12px; font-weight: bold; color: %1; padding: 4px 0;")
            .arg(TS(TEXT)));
    connect(selectAllCheck, &QCheckBox::toggled,
            this, &DeliveryPlannerWindow::onSelectAllToggled);
    leftLayout->addWidget(selectAllCheck);

    // Delivery points
    auto *destHeader = new QLabel("DESTINATIONS");
    destHeader->setStyleSheet(
        QString("font-size: 10px; font-weight: bold; color: %1; letter-spacing: 1px; margin-top: 4px;")
            .arg(TS(TEXT_MUTED)));
    leftLayout->addWidget(destHeader);

    for (const auto &node : nodes)
    {
        if (node.type == NodeType::DeliveryPoint)
        {
            auto *cb = new QCheckBox(QString::fromStdString(node.name));
            cb->setProperty("nodeId", node.id);
            cb->setStyleSheet("font-size: 12px; padding: 2px 0;");
            connect(cb, &QCheckBox::toggled,
                    this, &DeliveryPlannerWindow::onSelectionToggled);
            leftLayout->addWidget(cb);
            deliveryCheckboxes.append(cb);
        }
    }

    leftLayout->addSpacing(8);

    // Separator
    auto *sep2 = new QFrame;
    sep2->setFrameShape(QFrame::HLine);
    sep2->setStyleSheet(QString("color: %1;").arg(TS(BORDER_LIGHT)));
    leftLayout->addWidget(sep2);

    // Algorithm options
    visualizeCheck = new QCheckBox("Step-by-Step Visualization");
    visualizeCheck->setStyleSheet("font-size: 12px; color: #CBD5E1;");
    connect(visualizeCheck, &QCheckBox::toggled, this, &DeliveryPlannerWindow::onVisualizeToggled);
    leftLayout->addWidget(visualizeCheck);

    showIntermediateCheck = new QCheckBox("Show Intermediate Locations");
    showIntermediateCheck->setChecked(true);
    showIntermediateCheck->setStyleSheet("font-size: 12px; color: #CBD5E1;");
    connect(showIntermediateCheck, &QCheckBox::toggled,
            this, &DeliveryPlannerWindow::onShowIntermediateToggled);
    leftLayout->addWidget(showIntermediateCheck);

    leftLayout->addSpacing(8);

    // Action buttons
    optimizeBtn = makeAccentButton("Optimize Routes", "#10B981");
    optimizeBtn->setMinimumHeight(38);
    connect(optimizeBtn, &QPushButton::clicked, this, &DeliveryPlannerWindow::optimizeRoutes);
    leftLayout->addWidget(optimizeBtn);

    resetBtn = makeAccentButton("Reset All", "#64748B");
    resetBtn->setMinimumHeight(34);
    connect(resetBtn, &QPushButton::clicked, this, &DeliveryPlannerWindow::onResetAll);
    leftLayout->addWidget(resetBtn);

    leftLayout->addStretch();

    // ═══════════════════════════════════════════
    // RIGHT PANEL: Map + Tabs
    // ═══════════════════════════════════════════
    auto *rightPanel = new QWidget;
    rightPanel->setStyleSheet(QString("QWidget { background-color: %1; }").arg(TS(BG)));
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    mapView = new DeliveryMapView;
    mapView->setEdgeLabelsVisible(false);
    mapView->setApplyScalePadding(true);
    mapView->setShowIntermediateNodes(true);

    leftTabs = new QTabWidget;
    leftTabs->setStyleSheet(
        QString("QTabWidget::pane { border: none; background-color: %1; }"
                "QTabBar::tab { background-color: %2; color: %3;"
                "  padding: 8px 20px; font-size: 12px; font-weight: bold;"
                "  border: none; border-bottom: 2px solid transparent; }"
                "QTabBar::tab:selected { color: %4; border-bottom: 2px solid %4; }"
                "QTabBar::tab:hover { background-color: %5; }")
            .arg(TS(BG), TS(BG_SIDEBAR), TS(TEXT_MUTED), TS(BLUE), TS(BG_HOVER)));

    // ── Optimize Tab: clean road map ──
    auto *optimizeTab = new QWidget;
    auto *optimizeTabLayout = new QVBoxLayout(optimizeTab);
    optimizeTabLayout->setContentsMargins(0, 0, 0, 0);
    optimizeTabLayout->addWidget(mapView);

    // ── Results Tab: Dijkstra visualization + controls + 3-col results ──
    auto *resultsTab = new QWidget;
    auto *resultsTabLayout = new QVBoxLayout(resultsTab);
    resultsTabLayout->setContentsMargins(12, 10, 12, 10);
    resultsTabLayout->setSpacing(8);

    auto makeSectionLabel = [](const QString &text, const QString &color)
    {
        QLabel *l = new QLabel(text);
        l->setStyleSheet(QString("font-size: 11px; font-weight: bold;"
                                 " color: %1; letter-spacing: 1.5px;")
                             .arg(color));
        return l;
    };

    resultsTabLayout->addWidget(makeSectionLabel("DIJKSTRA VISUALIZATION", TS(BLUE)));

    vizView = new DeliveryMapView;
    vizView->setEdgeLabelsVisible(true);
    vizView->setMinimumHeight(380);
    vizView->setStyleSheet(
        QString("QGraphicsView { border: 1px solid %1; border-radius: 8px; }")
            .arg(TS(BORDER_LIGHT)));
    resultsTabLayout->addWidget(vizView, 2);

    legendBar = buildLegendWidget();
    resultsTabLayout->addWidget(legendBar);

    // ── Compact Playback Controls ──
    auto *playbackRow = new QHBoxLayout;
    playbackRow->setSpacing(6);
    playBtn = makeAccentButton("▶ Play", "#10B981");
    pauseBtn = makeAccentButton("⏸ Pause", "#F59E0B");
    nextBtn = makeAccentButton("⏭ Step", "#3B82F6");
    restartBtn = makeAccentButton("↻ Restart", "#64748B");

    playBtn->setEnabled(false);
    pauseBtn->setEnabled(false);
    nextBtn->setEnabled(false);
    restartBtn->setEnabled(false);

    connect(playBtn, &QPushButton::clicked, this, &DeliveryPlannerWindow::onPlay);
    connect(pauseBtn, &QPushButton::clicked, this, &DeliveryPlannerWindow::onPause);
    connect(nextBtn, &QPushButton::clicked, this, &DeliveryPlannerWindow::onNextStep);
    connect(restartBtn, &QPushButton::clicked, this, &DeliveryPlannerWindow::onRestart);

    speedCombo = new QComboBox;
    speedCombo->addItems({"Slow", "Normal", "Fast"});
    speedCombo->setCurrentIndex(1);
    connect(speedCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DeliveryPlannerWindow::onSpeedChanged);

    stepValueLabel = new QLabel("Step: 0 / 0");
    stepValueLabel->setStyleSheet(
        QString("font-weight: bold; color: %1; font-size: 12px;").arg(TS(TEXT)));

    vizProgressBar = new QProgressBar;
    vizProgressBar->setRange(0, 100);
    vizProgressBar->setValue(0);
    vizProgressBar->setTextVisible(false);
    vizProgressBar->setFixedHeight(8);
    vizProgressBar->setFixedWidth(120);
    vizProgressBar->setStyleSheet(
        QString("QProgressBar { background-color: %1; border-radius: 4px; }"
                "QProgressBar::chunk { background-color: %2; border-radius: 4px; }")
            .arg(TS(BG_CODE), TS(BLUE_DEEP)));

    playbackRow->addWidget(playBtn);
    playbackRow->addWidget(pauseBtn);
    playbackRow->addWidget(nextBtn);
    playbackRow->addWidget(restartBtn);
    playbackRow->addSpacing(12);
    playbackRow->addWidget(new QLabel("Speed:"));
    playbackRow->addWidget(speedCombo);
    playbackRow->addStretch();
    playbackRow->addWidget(stepValueLabel);
    playbackRow->addSpacing(8);
    playbackRow->addWidget(vizProgressBar);
    resultsTabLayout->addLayout(playbackRow);

    // ── Algorithm State Panel (compact single row) ──
    auto *algoBar = new QWidget;
    algoBar->setStyleSheet(
        QString("QWidget { background-color: %1; border-radius: 6px;"
                " border: 1px solid %2; }")
            .arg(TS(BG_PANEL), TS(BORDER_LIGHT)));
    auto *algoBarLayout = new QHBoxLayout(algoBar);
    algoBarLayout->setContentsMargins(12, 6, 12, 6);
    algoBarLayout->setSpacing(18);

    currentNodeLabel = new QLabel("Current: —");
    currentNodeLabel->setStyleSheet(
        QString("font-weight: bold; color: %1; font-size: 11px;").arg(TS(CYAN)));
    algoBarLayout->addWidget(currentNodeLabel);

    checkingNodeLabel = new QLabel("Checking: —");
    checkingNodeLabel->setStyleSheet(
        QString("font-weight: bold; color: %1; font-size: 11px;").arg(TS(ORANGE)));
    algoBarLayout->addWidget(checkingNodeLabel);

    bestTimeLabel = new QLabel("Best: —");
    bestTimeLabel->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(TS(TEXT_SOFT)));
    algoBarLayout->addWidget(bestTimeLabel);

    candidateTimeLabel = new QLabel("Candidate: —");
    candidateTimeLabel->setStyleSheet(
        QString("color: %1; font-size: 11px;").arg(TS(TEXT_SOFT)));
    algoBarLayout->addWidget(candidateTimeLabel);

    algoBarLayout->addStretch();

    statusLabel = new QLabel("Run optimization to begin.");
    statusLabel->setStyleSheet(
        QString("font-weight: bold; color: %1; font-size: 11px;").arg(TS(TEXT)));
    statusLabel->setWordWrap(true);
    algoBarLayout->addWidget(statusLabel);

    resultsTabLayout->addWidget(algoBar);

    // ── Divider ──
    auto *divider = new QFrame;
    divider->setFrameShape(QFrame::HLine);
    divider->setStyleSheet(QString("color: %1;").arg(TS(BORDER)));
    resultsTabLayout->addWidget(divider);

    // ── 3-Column Results Dashboard ──
    auto *resultsHeaderRow = new QHBoxLayout;
    resultsHeaderRow->setSpacing(8);
    resultsHeaderRow->addWidget(makeSectionLabel("OPTIMIZATION RESULTS", TS(GREEN)));
    resultsHeaderRow->addStretch();

    sortCombo = new QComboBox;
    sortCombo->addItems({"Fastest First", "Slowest First", "Alphabetical"});
    sortCombo->setStyleSheet(
        QString("QComboBox { background-color: %1; color: %2; border: 1px solid %3;"
                " border-radius: 4px; padding: 4px 8px; font-size: 11px; }"
                "QComboBox::drop-down { border: none; }"
                "QComboBox QAbstractItemView { background-color: %1; color: %2;"
                " selection-background-color: %4; }")
            .arg(TS(BG_INPUT), TS(TEXT), TS(BORDER), TS(BG_HOVER)));
    connect(sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DeliveryPlannerWindow::onSortChanged);
    resultsHeaderRow->addWidget(sortCombo);

    resultsTabLayout->addLayout(resultsHeaderRow);

    // Three-column container
    auto *threeColWidget = new QWidget;
    auto *threeColLayout = new QHBoxLayout(threeColWidget);
    threeColLayout->setContentsMargins(0, 6, 0, 0);
    threeColLayout->setSpacing(10);

    // Column 1: Summary Cards
    auto *col1Layout = new QVBoxLayout;
    col1Layout->setSpacing(8);
    summaryCardsWidget = buildSummaryCardsWidget();
    col1Layout->addWidget(summaryCardsWidget);
    col1Layout->addStretch();

    auto *col1Wrapper = new QWidget;
    col1Wrapper->setLayout(col1Layout);
    threeColLayout->addWidget(col1Wrapper, 1);

    // Column 2: Minimum Travel Times Table
    auto *col2Layout = new QVBoxLayout;
    col2Layout->setSpacing(6);
    auto *col2Title = new QLabel("MINIMUM TRAVEL TIMES");
    col2Title->setStyleSheet(
        QString("font-size: 10px; font-weight: bold; color: %1; letter-spacing: 1px;")
            .arg(TS(TEXT_MUTED)));
    col2Layout->addWidget(col2Title);

    // Placeholder for min travel times HTML
    auto *minTimesView = new QTextBrowser;
    minTimesView->setReadOnly(true);
    minTimesView->setOpenExternalLinks(false);
    minTimesView->setStyleSheet(
        QString("QTextBrowser { background-color: transparent; color: %1;"
                " border: none; font-size: 12px; }")
            .arg(TS(TEXT_SOFT)));
    minTimesView->setMaximumHeight(200);
    col2Layout->addWidget(minTimesView);
    col2Layout->addStretch();

    auto *col2Wrapper = new QWidget;
    col2Wrapper->setLayout(col2Layout);
    threeColLayout->addWidget(col2Wrapper, 1);

    // Column 3: Route Details (paginated)
    auto *col3Layout = new QVBoxLayout;
    col3Layout->setSpacing(6);
    auto *col3Title = new QLabel("ROUTE DETAILS");
    col3Title->setStyleSheet(
        QString("font-size: 10px; font-weight: bold; color: %1; letter-spacing: 1px;")
            .arg(TS(TEXT_MUTED)));
    col3Layout->addWidget(col3Title);

    routeDetails = new QTextEdit;
    routeDetails->setReadOnly(true);
    routeDetails->setStyleSheet(
        QString("QTextEdit { background-color: transparent; color: %1; border: none;"
                " padding: 4px; font-size: 12px; }")
            .arg(TS(TEXT_SOFT)));
    col3Layout->addWidget(routeDetails, 1);

    // Pagination controls
    auto *paginationRow = new QHBoxLayout;
    paginationRow->setSpacing(8);
    prevPageBtn = new QPushButton("◀ Prev");
    prevPageBtn->setEnabled(false);
    prevPageBtn->setStyleSheet(
        QString("QPushButton { background-color: %1; color: %2; border: 1px solid %3;"
                " border-radius: 4px; padding: 4px 10px; font-size: 11px; }"
                "QPushButton:disabled { color: %4; }"
                "QPushButton:hover { background-color: %5; }")
            .arg(TS(BG_PANEL), TS(TEXT), TS(BORDER), TS(TEXT_MUTED), TS(BG_HOVER)));
    connect(prevPageBtn, &QPushButton::clicked, this, &DeliveryPlannerWindow::onPrevPage);

    pageLabel = new QLabel("Page 1 of 1");
    pageLabel->setStyleSheet(
        QString("font-size: 11px; color: %1;").arg(TS(TEXT_MUTED)));
    pageLabel->setAlignment(Qt::AlignCenter);

    nextPageBtn = new QPushButton("Next ▶");
    nextPageBtn->setEnabled(false);
    nextPageBtn->setStyleSheet(
        QString("QPushButton { background-color: %1; color: %2; border: 1px solid %3;"
                " border-radius: 4px; padding: 4px 10px; font-size: 11px; }"
                "QPushButton:disabled { color: %4; }"
                "QPushButton:hover { background-color: %5; }")
            .arg(TS(BG_PANEL), TS(TEXT), TS(BORDER), TS(TEXT_MUTED), TS(BG_HOVER)));
    connect(nextPageBtn, &QPushButton::clicked, this, &DeliveryPlannerWindow::onNextPage);

    paginationRow->addStretch();
    paginationRow->addWidget(prevPageBtn);
    paginationRow->addWidget(pageLabel);
    paginationRow->addWidget(nextPageBtn);
    paginationRow->addStretch();
    col3Layout->addLayout(paginationRow);

    auto *col3Wrapper = new QWidget;
    col3Wrapper->setLayout(col3Layout);
    threeColLayout->addWidget(col3Wrapper, 2);

    resultsTabLayout->addWidget(threeColWidget, 1);

    // ── Learn Tab ──
    auto *learnTab = new QWidget;
    auto *learnTabLayout = new QVBoxLayout(learnTab);
    learnTabLayout->setContentsMargins(10, 10, 10, 10);

    auto *learnScroll = new QScrollArea;
    learnScroll->setWidgetResizable(true);
    learnScroll->setFrameShape(QFrame::NoFrame);

    learnContent = new QTextBrowser;
    learnContent->setReadOnly(true);
    learnContent->setOpenExternalLinks(false);
    learnContent->setStyleSheet(
        QString("QTextBrowser { background-color: transparent; color: %1; border: none; }")
            .arg(TS(TEXT_SOFT)));

    QString learnDoc =
        QString("<html><body style='font-family: Arial, sans-serif; font-size: 12px;"
                " color: %1; line-height: 150%;'>")
            .arg(TS(TEXT_SOFT))
        + buildAlgorithmExplainer()
        + buildDSAInsights()
        + buildDataDisclosure()
        + "</body></html>";
    learnContent->setHtml(learnDoc);

    learnScroll->setWidget(learnContent);
    learnTabLayout->addWidget(learnScroll);

    // Add tabs
    leftTabs->addTab(optimizeTab, "Optimize");
    leftTabs->addTab(resultsTab, "Results");
    leftTabs->addTab(learnTab, "Learn");

    rightLayout->addWidget(leftTabs, 1);

    // ═══════════════════════════════════════════
    // ASSEMBLE
    // ═══════════════════════════════════════════
    mainLayout->addWidget(leftPanel);
    mainLayout->addWidget(rightPanel, 1);

    // Visualization timer
    vizTimer = new QTimer(this);
    connect(vizTimer, &QTimer::timeout, this, &DeliveryPlannerWindow::advanceVisualizationStep);

    currentVizStep = 0;
    totalVizSteps = 0;
    isVisualizing = false;
    currentPage = 0;
    routesPerPage = 3;
    sortByIndex = 0;

    drawDeliveryMap();
}

void DeliveryPlannerWindow::initializeNodes()
{
    initializeDeliveryNetwork(nodes, graph);

    nodes[0].x = 150;  nodes[0].y = 350;
    nodes[1].x = 280;  nodes[1].y = 280;
    nodes[2].x = 180;  nodes[2].y = 480;
    nodes[3].x = 350;  nodes[3].y = 220;
    nodes[4].x = 100;  nodes[4].y = 240;
    nodes[5].x = 280;  nodes[5].y = 160;
    nodes[6].x = 220;  nodes[6].y = 420;
    nodes[7].x = 50;   nodes[7].y = 140;
    nodes[8].x = 400;  nodes[8].y = 300;
    nodes[9].x = 180;  nodes[9].y = 80;
    nodes[10].x = 500; nodes[10].y = 400;
    nodes[11].x = 350; nodes[11].y = 480;
    nodes[12].x = 520; nodes[12].y = 300;
    nodes[13].x = 450; nodes[13].y = 480;
    nodes[14].x = 500; nodes[14].y = 220;
    nodes[15].x = 500; nodes[15].y = 350;
    nodes[16].x = 160; nodes[16].y = 500;
    nodes[17].x = 250; nodes[17].y = 530;
    nodes[18].x = 20;  nodes[18].y = 60;
    nodes[19].x = 100; nodes[19].y = 30;
    nodes[20].x = 600; nodes[20].y = 440;
    nodes[21].x = 580; nodes[21].y = 480;
}

void DeliveryPlannerWindow::drawDeliveryMap()
{
    mapView->drawBaseGraph(nodes, graph);
}

// Re-render the clean Optimize map: selected destinations get amber rings and,
// if an optimization has already run, the final routes stay highlighted.
void DeliveryPlannerWindow::refreshOptimizeMap()
{
    std::set<int> ids;
    for (auto *cb : deliveryCheckboxes)
        if (cb->isChecked())
            ids.insert(cb->property("nodeId").toInt());
    mapView->setSelectedNodes(ids);

    mapView->drawBaseGraph(nodes, graph);
    if (!lastResults.empty())
    {
        vector<vector<int>> paths;
        for (const auto &r : lastResults)
            paths.push_back(r.path);
        mapView->highlightPaths(paths, nodes);
    }
}

void DeliveryPlannerWindow::onSelectionToggled(bool /*checked*/)
{
    // Clear stale optimization results when selection changes
    if (!lastResults.empty())
    {
        lastResults.clear();
        lastMinTravelTimes.clear();
        lastSelectedIds.clear();
        sortedResults.clear();
        routeDetails->clear();
        refreshSummaryCards();
        currentPage = 0;
        updatePageButtons();
    }
    refreshOptimizeMap();
}

void DeliveryPlannerWindow::onSelectAllToggled(bool checked)
{
    for (auto *cb : deliveryCheckboxes)
        cb->setChecked(checked);
}

void DeliveryPlannerWindow::onShowIntermediateToggled(bool checked)
{
    mapView->setShowIntermediateNodes(checked);
    refreshOptimizeMap();
}

void DeliveryPlannerWindow::onSortChanged(int index)
{
    sortByIndex = index;
    if (!lastResults.empty())
    {
        refreshResultsPage();
    }
}

void DeliveryPlannerWindow::onPrevPage()
{
    if (currentPage > 0)
    {
        currentPage--;
        refreshResultsPage();
    }
}

void DeliveryPlannerWindow::onNextPage()
{
    int totalPages = (int)ceil((double)sortedResults.size() / routesPerPage);
    if (currentPage < totalPages - 1)
    {
        currentPage++;
        refreshResultsPage();
    }
}

void DeliveryPlannerWindow::onResetAll()
{
    vizTimer->stop();
    isVisualizing = false;

    for (auto *cb : deliveryCheckboxes)
        cb->setChecked(false);
    selectAllCheck->setChecked(false);

    lastResults.clear();
    lastMinTravelTimes.clear();
    lastSelectedIds.clear();
    sortedResults.clear();
    vizSteps.clear();
    currentVizStep = 0;
    totalVizSteps = 0;
    currentPage = 0;
    sortByIndex = 0;
    sortCombo->setCurrentIndex(0);

    refreshOptimizeMap();

    vizView->drawBaseGraph(nodes, graph);

    routeDetails->clear();
    refreshSummaryCards();
    updatePageButtons();
    statusLabel->setText("Run optimization to begin.");
    statusLabel->setStyleSheet(
        QString("font-weight: bold; color: %1; font-size: 11px;").arg(TS(TEXT)));
    currentNodeLabel->setText("Current: —");
    checkingNodeLabel->setText("Checking: —");
    bestTimeLabel->setText("Best: —");
    candidateTimeLabel->setText("Candidate: —");
    stepValueLabel->setText("Step: 0 / 0");
    vizProgressBar->setValue(0);

    playBtn->setEnabled(false);
    pauseBtn->setEnabled(false);
    nextBtn->setEnabled(false);
    restartBtn->setEnabled(false);

    leftTabs->setCurrentIndex(0);
}

// Legend strip below the Dijkstra graph — a real widget row, so it can never
// cover nodes or labels the way an in-scene overlay could.
QWidget *DeliveryPlannerWindow::buildLegendWidget()
{
    auto *bar = new QWidget;
    auto *lay = new QHBoxLayout(bar);
    lay->setContentsMargins(2, 0, 2, 0);
    lay->setSpacing(6);

    auto addEntry = [&](const QString &label, const QColor &color, bool isLine)
    {
        auto *sw = new QLabel;
        sw->setFixedSize(isLine ? QSize(20, 5) : QSize(13, 13));
        sw->setStyleSheet(QString("background-color: %1; border-radius: %2;")
                              .arg(color.name())
                              .arg(isLine ? "2px" : "6px"));
        sw->setAlignment(Qt::AlignVCenter);
        auto *tx = new QLabel(label);
        tx->setStyleSheet(
            QString("font-size: 11px; font-weight: bold; color: %1;").arg(TS(TEXT_SOFT)));
        lay->addWidget(sw);
        lay->addWidget(tx);
    };

    addEntry("Current Node", Theme::nodeCurrent(), false);
    addEntry("Checking Node", Theme::nodeChecking(), false);
    addEntry("Visited", Theme::nodeVisitedRing(), false);
    addEntry("Relaxed Edge", Theme::edgeRelaxed(), true);
    addEntry("Final Route", Theme::edgeFinal(), true);

    lay->addStretch();
    auto *cap = new QLabel("Objective: Minimum Travel Time · node/edge values in minutes");
    cap->setStyleSheet(
        QString("font-size: 11px; font-style: italic; color: %1;").arg(TS(TEXT_MUTED)));
    lay->addWidget(cap);

    return bar;
}

QWidget *DeliveryPlannerWindow::buildSummaryCardsWidget()
{
    auto *container = new QWidget;
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *titleLbl = new QLabel("SUMMARY");
    titleLbl->setStyleSheet(
        QString("font-size: 10px; font-weight: bold; color: %1; letter-spacing: 1px;")
            .arg(TS(TEXT_MUTED)));
    layout->addWidget(titleLbl);

    auto *cardsLayout = new QGridLayout;
    cardsLayout->setSpacing(8);

    cardsLayout->addWidget(makeSummaryCard("TOTAL ROUTES", summaryRoutesValue, TS(CARD_ROUTES)), 0, 0);
    cardsLayout->addWidget(makeSummaryCard("FASTEST", summaryFastestValue, TS(CARD_FASTEST)), 0, 1);
    cardsLayout->addWidget(makeSummaryCard("TOTAL DISTANCE", summaryTotalDistValue, TS(CARD_DISTANCE)), 1, 0);
    cardsLayout->addWidget(makeSummaryCard("TOTAL TIME", summaryTotalTimeValue, TS(ORANGE)), 1, 1);

    layout->addLayout(cardsLayout);
    layout->addStretch();
    return container;
}

void DeliveryPlannerWindow::refreshSummaryCards()
{
    if (lastResults.empty())
    {
        summaryRoutesValue->setText("0");
        summaryFastestValue->setText("—");
        summaryTotalDistValue->setText("— km");
        summaryTotalTimeValue->setText("— min");
        return;
    }

    double totalTime = 0, totalDist = 0, fastest = 1e18;
    for (const auto &r : lastResults)
    {
        totalTime += r.travelTimeMinutes;
        totalDist += r.distanceKm;
        if (r.travelTimeMinutes < fastest)
            fastest = r.travelTimeMinutes;
    }

    summaryRoutesValue->setText(QString::number(lastResults.size()));
    summaryFastestValue->setText(QString::number(fastest, 'f', 1) + " min");
    summaryTotalDistValue->setText(QString::number(totalDist, 'f', 1) + " km");
    summaryTotalTimeValue->setText(QString::number(totalTime, 'f', 1) + " min");
}

void DeliveryPlannerWindow::refreshResultsPage()
{
    sortedResults = lastResults;

    // Sort
    std::sort(sortedResults.begin(), sortedResults.end(),
        [this](const DeliveryResult &a, const DeliveryResult &b)
        {
            switch (sortByIndex)
            {
            case 0: return a.travelTimeMinutes < b.travelTimeMinutes;
            case 1: return a.travelTimeMinutes > b.travelTimeMinutes;
            case 2: return nodes[a.nodeId].name < nodes[b.nodeId].name;
            default: return a.travelTimeMinutes < b.travelTimeMinutes;
            }
        });

    int totalPages = (int)ceil((double)sortedResults.size() / routesPerPage);
    if (totalPages < 1) totalPages = 1;
    if (currentPage >= totalPages) currentPage = totalPages - 1;

    // Compute summary stats
    double totalTime = 0, totalDist = 0, fastest = 1e18;
    QString fastestName;
    for (const auto &r : lastResults)
    {
        totalTime += r.travelTimeMinutes;
        totalDist += r.distanceKm;
        if (r.travelTimeMinutes < fastest)
        {
            fastest = r.travelTimeMinutes;
            fastestName = QString::fromStdString(nodes[r.nodeId].name);
        }
    }

    // Build HTML for current page
    QString html = QString("<html><body style='font-family: Arial, sans-serif;"
                           " font-size: 12px; color: %1; line-height: 140%;'>")
                       .arg(TS(TEXT_SOFT));

    // Summary header (for test compatibility)
    html += QString("<div style='margin-bottom: 8px; padding: 8px;"
                    " background-color: %1; border-radius: 4px;'>"
                    "<div style='margin-bottom: 4px;'>"
                    "<span style='font-weight: bold; color: %2;'>Minimum Travel Times</span>"
                    "</div>"
                    "<div style='font-size: 12px;'>"
                    "<span style='color: %3;'>Routes:</span> "
                    "<b style='color: %4;'>%5</b> &nbsp;&nbsp; "
                    "<span style='color: %3;'>Total Time:</span> "
                    "<b style='color: %4;'>%6 min</b> &nbsp;&nbsp; "
                    "<span style='color: %3;'>Fastest:</span> "
                    "<b style='color: %5;'>%7</b> (%8 min)"
                    "</div></div>")
                .arg(TS(BG_PANEL), TS(BLUE), TS(TEXT_MUTED), TS(TEXT),
                     QString::number(lastResults.size()),
                     QString::number(totalTime, 'f', 1),
                     fastestName, QString::number(fastest, 'f', 1));

    int start = currentPage * routesPerPage;
    int end = min(start + routesPerPage, (int)sortedResults.size());

    for (int i = start; i < end; i++)
    {
        const auto &result = sortedResults[i];
        const Node &dest = nodes[result.nodeId];

        html += QString("<div style='margin-bottom: 10px; padding: 8px;"
                        " background-color: %1; border-radius: 6px;"
                        " border-left: 3px solid %2;'>")
                    .arg(TS(BG_PANEL), TS(BLUE_DEEP));

        html += QString("<div style='font-weight: bold; font-size: 13px; color: %1;"
                        " margin-bottom: 4px;'>%2</div>")
                    .arg(TS(TEXT), QString::fromStdString(dest.name));

        // Path
        html += "<div style='margin-bottom: 4px;'>";
        for (size_t j = 0; j < result.path.size(); j++)
        {
            html += QString("<span style='color: %1;'>%2</span>")
                        .arg(j == 0 ? TS(BLUE) : TS(TEXT))
                        .arg(QString::fromStdString(nodes[result.path[j]].name));
            if (j < result.path.size() - 1)
                html += QString(" <span style='color: %1;'>&rarr;</span> ").arg(TS(CYAN));
        }
        html += "</div>";

        // Stats
        html += QString("<div style='font-size: 11px; color: %1;'>"
                        "<b style='color: %2;'>%3 min</b> · "
                        "%4 km · %5 segments</div>")
                    .arg(TS(TEXT_MUTED), TS(GREEN),
                         QString::number(result.travelTimeMinutes, 'f', 1),
                         QString::number(result.distanceKm, 'f', 1),
                         QString::number(result.path.size() - 1));

        html += "</div>";
    }

    html += "</body></html>";
    routeDetails->setHtml(html);

    updatePageButtons();
}

void DeliveryPlannerWindow::updatePageButtons()
{
    int totalPages = (int)ceil((double)sortedResults.size() / routesPerPage);
    if (totalPages < 1) totalPages = 1;

    pageLabel->setText(QString("Page %1 of %2").arg(currentPage + 1).arg(totalPages));
    prevPageBtn->setEnabled(currentPage > 0);
    nextPageBtn->setEnabled(currentPage < totalPages - 1);
}

QVector<int> DeliveryPlannerWindow::selectedDeliveryPointIds()
{
    QVector<int> ids;
    for (auto *cb : deliveryCheckboxes)
    {
        if (cb->isChecked())
            ids.append(cb->property("nodeId").toInt());
    }
    return ids;
}

void DeliveryPlannerWindow::setStatusText(const QString &text, const QString &color)
{
    statusLabel->setStyleSheet(
        QString("font-weight: bold; color: %1; font-size: 12px;").arg(color));
    statusLabel->setText("Status: " + text);
}

void DeliveryPlannerWindow::showOptimizingState()
{
    routeDetails->setHtml(QString(
        "<html><body style='font-family: Arial, sans-serif;'>"
        "<div style='margin-top: 20px; text-align: center;'>"
        "<div style='font-size: 14px; font-weight: bold; color: %1;'>"
        "Dijkstra is running&hellip;</div>"
        "<div style='margin-top: 6px; color: %2;'>"
        "Routes will appear here when the algorithm completes.</div>"
        "</div></body></html>")
        .arg(TS(BLUE), TS(TEXT_MUTED)));

    summaryRoutesValue->setText("...");
    summaryFastestValue->setText("...");
    summaryTotalDistValue->setText("...");
    summaryTotalTimeValue->setText("...");
}

void DeliveryPlannerWindow::optimizeRoutes()
{
    QVector<int> selectedIds = selectedDeliveryPointIds();

    if (selectedIds.isEmpty())
    {
        QMessageBox::warning(this, "No Selection",
                             "Please select at least one delivery point.");
        return;
    }

    vizTimer->stop();
    isVisualizing = false;

    // Jump to the Results tab right away: the Dijkstra animation plays there
    // and the final routes appear below it automatically when it completes.
    leftTabs->setCurrentIndex(1);

    int warehouseId = 0;

    // Remember the selection for the dynamic results table.
    lastSelectedIds.assign(selectedIds.cbegin(), selectedIds.cend());

    if (visualizeCheck->isChecked())
    {
        // Show a clear in-progress state while the animation runs.
        showOptimizingState();

        DijkstraVisualizer visualizer;
        visualizer.run(warehouseId, graph, nodes);

        vizSteps = visualizer.getSteps();
        totalVizSteps = (int)vizSteps.size();
        currentVizStep = 0;

        const vector<double> &minTT = visualizer.getFinalMinTravelTimes();
        const vector<int> &prev = visualizer.getFinalPrevious();
        lastMinTravelTimes = minTT;

        lastResults.clear();
        for (int id : selectedIds)
        {
            if (minTT[id] > 1e17)
                continue;
            auto path = reconstructPath(warehouseId, id, prev, nodes);
            double tt = calculatePathTime(path, graph);
            double dist = calculatePathDistance(path, graph);
            lastResults.push_back({id, path, tt, dist});
        }

        nextBtn->setEnabled(true);
        restartBtn->setEnabled(true);
        playBtn->setEnabled(false);
        pauseBtn->setEnabled(false);
        vizProgressBar->setRange(0, totalVizSteps);
        vizProgressBar->setValue(0);
        isVisualizing = true;

        displayVisualizationStep(0);
        onPlay();
    }
    else
    {
        vector<double> minTT;
        vector<int> prev;
        dijkstra(warehouseId, graph, minTT, prev);
        lastMinTravelTimes = minTT;

        lastResults.clear();
        for (int id : selectedIds)
        {
            if (minTT[id] > 1e17)
                continue;
            auto path = reconstructPath(warehouseId, id, prev, nodes);
            double tt = calculatePathTime(path, graph);
            double dist = calculatePathDistance(path, graph);
            lastResults.push_back({id, path, tt, dist});
        }

        // No animation requested: jump straight to the final state.
        playBtn->setEnabled(false);
        pauseBtn->setEnabled(false);
        nextBtn->setEnabled(false);
        restartBtn->setEnabled(false);
        showFinalResults();
    }
}

void DeliveryPlannerWindow::onVisualizeToggled(bool checked)
{
    if (!checked)
    {
        vizTimer->stop();
        isVisualizing = false;
        playBtn->setEnabled(false);
        pauseBtn->setEnabled(false);
        nextBtn->setEnabled(false);
        restartBtn->setEnabled(false);
    }
}

void DeliveryPlannerWindow::onPlay()
{
    if (currentVizStep >= totalVizSteps - 1)
    {
        currentVizStep = totalVizSteps - 1;
        showFinalResults();
        return;
    }
    vizTimer->start(getSpeedMs());
    playBtn->setEnabled(false);
    pauseBtn->setEnabled(true);
}

void DeliveryPlannerWindow::onPause()
{
    vizTimer->stop();
    playBtn->setEnabled(true);
    pauseBtn->setEnabled(false);
}

void DeliveryPlannerWindow::onNextStep()
{
    vizTimer->stop();
    playBtn->setEnabled(true);
    pauseBtn->setEnabled(false);

    if (currentVizStep < totalVizSteps - 1)
    {
        currentVizStep++;
        displayVisualizationStep(currentVizStep);
    }
    else
    {
        showFinalResults();
    }
}

void DeliveryPlannerWindow::onRestart()
{
    vizTimer->stop();
    playBtn->setEnabled(true);
    pauseBtn->setEnabled(false);
    currentVizStep = 0;
    displayVisualizationStep(0);
}

void DeliveryPlannerWindow::onSpeedChanged(int index)
{
    if (vizTimer->isActive())
    {
        vizTimer->stop();
        vizTimer->start(getSpeedMs());
    }
    (void)index;
}

int DeliveryPlannerWindow::getSpeedMs() const
{
    switch (speedCombo->currentIndex())
    {
    case 0: return 1200;
    case 1: return 600;
    case 2: return 200;
    default: return 600;
    }
}

void DeliveryPlannerWindow::advanceVisualizationStep()
{
    if (currentVizStep < totalVizSteps - 1)
    {
        currentVizStep++;
        displayVisualizationStep(currentVizStep);
    }
    else
    {
        vizTimer->stop();
        playBtn->setEnabled(true);
        pauseBtn->setEnabled(false);
        showFinalResults();
    }
}

void DeliveryPlannerWindow::displayVisualizationStep(int stepIndex)
{
    if (stepIndex < 0 || stepIndex >= totalVizSteps)
        return;

    const DijkstraStep &step = vizSteps[stepIndex];

    stepValueLabel->setText(QString("Step: %1 / %2").arg(stepIndex + 1).arg(totalVizSteps));
    vizProgressBar->setValue(stepIndex);

    // Update algorithm state panel
    if (step.currentNode >= 0 && step.currentNode < (int)nodes.size())
        currentNodeLabel->setText("Current: " + QString::fromStdString(nodes[step.currentNode].name));
    else
        currentNodeLabel->setText("Current: —");

    if (step.neighborNode >= 0 && step.neighborNode < (int)nodes.size())
        checkingNodeLabel->setText("Checking: " + QString::fromStdString(nodes[step.neighborNode].name));
    else
        checkingNodeLabel->setText("Checking: —");

    // Build status text from step type
    QString statusText;
    QString statusColor = TS(TEXT);
    switch (step.type)
    {
    case DijkstraStepType::INIT_SOURCE:
        statusText = "Initializing source node";
        statusColor = TS(BLUE);
        currentNodeLabel->setText("Current: " + QString::fromStdString(nodes[step.currentNode].name));
        checkingNodeLabel->setText("Checking: —");
        bestTimeLabel->setText("Best: 0.0 min");
        candidateTimeLabel->setText("Candidate: —");
        break;
    case DijkstraStepType::SELECT_MIN:
        statusText = "Selecting minimum travel time node";
        statusColor = TS(CYAN);
        bestTimeLabel->setText("Best: " + QString::number(step.minTravelTimes[step.currentNode], 'f', 1) + " min");
        candidateTimeLabel->setText("Candidate: —");
        break;
    case DijkstraStepType::MARK_VISITED:
        statusText = "Node finalized (visited)";
        statusColor = TS(GREEN);
        break;
    case DijkstraStepType::EXAMINE_NEIGHBOR:
        statusText = "Examining neighbor";
        statusColor = TS(ORANGE);
        break;
    case DijkstraStepType::RELAX_EDGE:
    {
        double oldTime = step.minTravelTimes[step.neighborNode];
        double edgeTime = step.minTravelTimes[step.currentNode];
        for (const Edge &e : graph[step.currentNode])
        {
            if (e.destination == step.neighborNode)
            {
                edgeTime = e.travelTimeMinutes;
                break;
            }
        }
        double newTime = step.minTravelTimes[step.currentNode] + edgeTime;
        bestTimeLabel->setText("Best: " + QString::number(oldTime, 'f', 1) + " min");
        candidateTimeLabel->setText("Candidate: " + QString::number(newTime, 'f', 1) + " min");
        statusText = "Edge relaxed — shorter path found";
        statusColor = TS(GREEN);
        break;
    }
    case DijkstraStepType::SKIP_STALE:
        statusText = "Stale entry skipped";
        statusColor = TS(ORANGE);
        bestTimeLabel->setText("Best: " + QString::number(step.minTravelTimes[step.currentNode], 'f', 1) + " min");
        candidateTimeLabel->setText("Candidate: —");
        break;
    case DijkstraStepType::DONE:
        statusText = "Algorithm complete";
        statusColor = TS(GREEN);
        currentNodeLabel->setText("Current: —");
        checkingNodeLabel->setText("Checking: —");
        bestTimeLabel->setText("Best: —");
        candidateTimeLabel->setText("Candidate: —");
        break;
    }
    setStatusText(statusText, statusColor);

    VisualizationState vizState;
    vizState.minTravelTimes = step.minTravelTimes;
    for (size_t i = 0; i < step.visited.size(); i++)
    {
        if (step.visited[i])
            vizState.visitedNodes.insert(static_cast<int>(i));
    }

    switch (step.type)
    {
    case DijkstraStepType::INIT_SOURCE:
    case DijkstraStepType::SELECT_MIN:
    case DijkstraStepType::MARK_VISITED:
    case DijkstraStepType::SKIP_STALE:
        vizState.currentNode = step.currentNode;
        break;
    case DijkstraStepType::EXAMINE_NEIGHBOR:
    case DijkstraStepType::RELAX_EDGE:
        vizState.currentNode = step.currentNode;
        vizState.neighborNode = step.neighborNode;
        vizState.relaxedFrom = step.currentNode;
        vizState.relaxedTo = step.neighborNode;
        break;
    case DijkstraStepType::DONE:
        break;
    }

    vizView->drawVisualizationFrame(nodes, graph, vizState);
}

void DeliveryPlannerWindow::showFinalResults()
{
    if (lastResults.empty())
    {
        routeDetails->setHtml(QString(
            "<html><body style='font-family: Arial, sans-serif;'>"
            "<div style='margin-top: 20px; text-align: center; font-size: 14px;"
            " font-weight: bold; color: %1;'>No reachable delivery points found.</div>"
            "</body></html>")
            .arg(TS(RED)));
        refreshSummaryCards();
        return;
    }

    // Refresh summary cards
    refreshSummaryCards();

    // Refresh paginated route details
    currentPage = 0;
    refreshResultsPage();

    // Clean Optimize map keeps showing the network with final routes on top.
    refreshOptimizeMap();

    // Results graph final frame: same network, routes highlighted.
    vizView->drawBaseGraph(nodes, graph);
    vector<vector<int>> paths;
    for (const auto &r : lastResults)
        paths.push_back(r.path);
    vizView->highlightPaths(paths, nodes);

    if (isVisualizing && !vizSteps.empty())
    {
        currentVizStep = totalVizSteps - 1;
        vizProgressBar->setValue(totalVizSteps);
        stepValueLabel->setText(QString("Step: %1 / %1 (Complete)").arg(totalVizSteps));
        setStatusText("Algorithm complete", TS(GREEN));
    }
}

void DeliveryPlannerWindow::onRouteClicked(int /*routeIndex*/)
{
    // Route details are now displayed in paginated view; no click-to-navigate needed.
}

// ── Learn tab content (dark-theme HTML; educational text unchanged) ─────────

static const char *LEARN_H3 =
    "color:#60A5FA;font-size:14px;font-weight:bold;margin:18px 0 6px 0;";
static const char *LEARN_PRE =
    "background-color:#111C2E;color:#7DD3FC;padding:8px;border-radius:4px;";
static const char *LEARN_TH =
    "background-color:#273549;color:#F1F5F9;font-weight:bold;padding:4px 8px;";
static const char *LEARN_TD = "color:#CBD5E1;padding:4px 8px;";
static const char *LEARN_TD_ALT = "color:#CBD5E1;padding:4px 8px;background-color:#1E293B;";

QString DeliveryPlannerWindow::buildAlgorithmExplainer()
{
    return QString(
        "<h3 style='%1'>1. Problem</h3>"
        "<p>Find the <b>fastest route</b> from a warehouse to multiple delivery points "
        "on a road network where different roads have different travel times.</p>"

        "<h3 style='%1'>2. Graph Representation</h3>"
        "<p>The road network is modeled as a <b>weighted undirected graph</b>.</p>"
        "<ul>"
        "<li><b>Vertices:</b> Warehouse, junctions, delivery points (22 nodes)</li>"
        "<li><b>Edges:</b> Road connections (29 bidirectional edges)</li>"
        "<li><b>Storage:</b> Weighted adjacency list</li>"
        "</ul>"

        "<h3 style='%1'>3. Edge Weight</h3>"
        "<p>Each edge stores:</p>"
        "<ul>"
        "<li><b>distanceKm</b> — physical road length</li>"
        "<li><b>averageSpeedKmph</b> — assumed speed based on road condition</li>"
        "<li><b>travelTimeMinutes</b> = (distanceKm / averageSpeedKmph) × 60</li>"
        "<li><b>roadCondition</b> — Main Road / Urban / Congested / Local</li>"
        "<p><b>Speed ranges in this network:</b> Main Road 35–40, "
        "Urban 28–32, Congested 15–22, Local 25–28 km/h</p>"
        "</ul>"
        "<p><b>Dijkstra uses travelTimeMinutes as the edge weight.</b></p>"

        "<h3 style='%1'>4. Dijkstra's Algorithm</h3>"
        "<ol>"
        "<li>Set warehouse travel time to 0, all others to infinity.</li>"
        "<li>Select the unvisited node with smallest known travel time.</li>"
        "<li>Examine each neighbor: compute candidate = currentTime + edgeTime.</li>"
        "<li>If candidate &lt; bestTime[neighbor], update it (relaxation).</li>"
        "<li>Mark node as visited (finalized).</li>"
        "<li>Repeat until all destinations are reached.</li>"
        "</ol>"

        "<h3 style='%1'>5. Priority Queue / Min-Heap</h3>"
        "<p>The algorithm uses a <b>min-heap priority queue</b> ordered by travel time. "
        "This ensures the node with the smallest known travel time is always selected first.</p>"
        "<p>Implementation: <code style='background-color:#111C2E;color:#7DD3FC;"
        "padding:1px 4px;border-radius:3px;'>std::priority_queue&lt;pair&lt;double,int&gt;, "
        "vector&lt;...&gt;, greater&lt;...&gt;&gt;</code></p>"

        "<h3 style='%1'>6. Relaxation</h3>"
        "<pre style='%2'>"
        "newTime = bestTime[current] + edge.travelTimeMinutes\n"
        "if (newTime &lt; bestTime[neighbor])\n"
        "    bestTime[neighbor] = newTime\n"
        "    previous[neighbor] = current</pre>"

        "<h3 style='%1'>7. Path Reconstruction</h3>"
        "<p>After Dijkstra completes, trace back from destination to warehouse "
        "using the <code style='background-color:#111C2E;color:#7DD3FC;"
        "padding:1px 4px;border-radius:3px;'>previous[]</code> array to reconstruct "
        "the optimal path.</p>"

        "<h3 style='%1'>8. Complexity</h3>"
        "<table style='border-collapse: collapse; width: 100%;'>"
        "<tr><td style='%3'>Time</td>"
        "<td style='%4'><b style='color:#34D399;'>O((V + E) log V)</b></td></tr>"
        "<tr><td style='%5'>Space</td>"
        "<td style='%6'><b style='color:#34D399;'>O(V + E)</b></td></tr>"
        "</table>"
        "<p>V = 22 nodes, E = 29 edges (58 directed)</p>"

        "<h3 style='%1'>9. Key Insight</h3>"
        "<p>Dijkstra optimizes <b>minimum travel time</b>, not shortest physical distance. "
        "A shorter road may be slower due to congestion, while a longer road may be faster.</p>"
        "<p><b style='color:#34D399;'>Edge weight = estimated travel time</b></p>"
        "<p><b style='color:#34D399;'>Dijkstra selects the route with minimum total "
        "travel time</b></p>")
        .arg(LEARN_H3, LEARN_PRE, LEARN_TH, LEARN_TD, LEARN_TH, LEARN_TD_ALT);
}

QString DeliveryPlannerWindow::buildDSAInsights()
{
    return QString(
        "<h3 style='%1'>Graph Properties</h3>"
        "<table style='width: 100%; border-collapse: collapse;'>"
        "<tr><td style='%2' width='40%'>Graph Type</td>"
        "<td style='%3'>Weighted, Undirected</td></tr>"
        "<tr><td style='%4' width='40%'>Edge Weight</td>"
        "<td style='%5'>Simulated Travel Time (minutes)</td></tr>"
        "<tr><td style='%2' width='40%'>Data Structure</td>"
        "<td style='%3'>Weighted Adjacency List</td></tr>"
        "<tr><td style='%4' width='40%'>Priority Structure</td>"
        "<td style='%5'>Min-Heap (Priority Queue)</td></tr>"
        "<tr><td style='%2' width='40%'>Algorithm</td>"
        "<td style='%3'>Dijkstra's Shortest Path</td></tr>"
        "<tr><td style='%4' width='40%'>Nodes</td>"
        "<td style='%5'>22 (1 warehouse, 13 junctions, 8 delivery points)</td></tr>"
        "<tr><td style='%2' width='40%'>Edges</td>"
        "<td style='%3'>29 bidirectional road segments</td></tr>"
        "</table>")
        .arg(LEARN_H3, LEARN_TH, LEARN_TD, LEARN_TH, LEARN_TD_ALT);
}

QString DeliveryPlannerWindow::buildDataDisclosure()
{
    return QString(
        "<h3 style='%1'>Data / Simulation Information</h3>"
        "<p><b>Data Mode: Simulated Road Network</b></p>"
        "<p>Travel times are simulated estimates based on road distance and varying "
        "assumed vehicle speeds/road conditions.</p>"
        "<p>Formula: <b>Travel Time = (Distance / Speed) × 60</b></p>"
        "<table style='border-collapse: collapse; width: 100%;'>"
        "<tr><td style='%2'>Main Road</td>"
        "<td style='%3'>35 - 40 km/h</td></tr>"
        "<tr><td style='%4'>Urban</td>"
        "<td style='%5'>28 - 32 km/h</td></tr>"
        "<tr><td style='%2'>Congested</td>"
        "<td style='%3'>15 - 22 km/h</td></tr>"
        "<tr><td style='%4'>Local</td>"
        "<td style='%5'>25 - 28 km/h</td></tr>"
        "</table>"
        "<p style='margin-top: 8px;'>Different road conditions produce different speeds, "
        "demonstrating why Dijkstra optimizing travel time yields different results "
        "than shortest physical distance.</p>"
        "<p><b>This is simulated data for academic demonstration. "
        "No real-time traffic, GPS, or external API is used.</b></p>")
        .arg(LEARN_H3, LEARN_TH, LEARN_TD, LEARN_TH, LEARN_TD_ALT);
}
