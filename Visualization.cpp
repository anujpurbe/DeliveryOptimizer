#include "Visualization.h"
#include "Theme.h"
#include <algorithm>
#include <climits>
#include <QString>
#include <cmath>

using namespace std;

// ── Dark-theme HTML building blocks ──────────────────────────────────────────
#define S(x) Theme::qstr(Theme::x)

static const QString CSS_BODY =
    QString("font-family: Arial, sans-serif; color: %1; background-color: transparent;")
        .arg(S(TEXT));

static const QString CSS_CARD =
    QString("margin-bottom: 10px; padding: 10px; border-left: 3px solid %1;"
            " background-color: %2; border-radius: 4px;")
        .arg(S(BLUE_DEEP), S(BG_ELEV));

static const QString CSS_SECTION =
    QString("padding: 8px; margin-bottom: 6px; border: 1px solid %1;"
            " border-radius: 4px; background-color: %2;")
        .arg(S(BORDER), S(BG_PANEL));

static const QString CSS_GREEN_BOX =
    QString("border-left: 3px solid %1; background-color: %2;"
            " padding: 8px; border-radius: 4px; margin-top: 8px;")
        .arg(S(GREEN), S(BG_PANEL));

static const QString CSS_LABEL = QString("color: %1; font-weight: bold;").arg(S(BLUE));
static const QString CSS_VALUE = QString("color: %1; font-weight: bold;").arg(S(TEXT));
static const QString CSS_MUTED = QString("color: %1;").arg(S(TEXT_MUTED));
static const QString CSS_HEADER = QString("font-size: 17px; font-weight: bold; color: %1;").arg(S(BLUE));
static const QString CSS_SUBHEADER = QString("font-size: 14px; font-weight: bold; color: %1;").arg(S(TEXT));
static const QString CSS_INF = QString("color: %1; font-weight: bold;").arg(S(RED));

static QString tableHeaderCell(const QString &text)
{
    return QString("<td style='background-color: %1; color: %2; font-weight: bold;"
                   " padding: 5px 10px; font-size: 12px;'>%3</td>")
        .arg(S(BG_CODE), S(TEXT), text);
}

static QString tableCell(const QString &text, bool zebra)
{
    return QString("<td style='color: %1; padding: 5px 10px; font-size: 12px;%2'>%3</td>")
        .arg(S(TEXT_SOFT), zebra ? QString(" background-color: %1;").arg(S(BG_PANEL)) : QString(),
             text);
}

static QString tableTimeCell(const QString &html, bool zebra)
{
    return QString("<td align='right' style='color: %1; font-weight: bold; padding: 5px 10px;"
                   " font-size: 12px;%2'>%3</td>")
        .arg(S(TEXT), zebra ? QString(" background-color: %1;").arg(S(BG_PANEL)) : QString(),
             html);
}

static double findEdgeTime(const vector<vector<Edge>> &graph, int from, int to)
{
    for (const Edge &e : graph[from])
    {
        if (e.destination == to)
            return e.travelTimeMinutes;
    }
    return 0.0;
}

static double findEdgeDist(const vector<vector<Edge>> &graph, int from, int to)
{
    for (const Edge &e : graph[from])
    {
        if (e.destination == to)
            return e.distanceKm;
    }
    return 0.0;
}

static QString fmt1(double v)
{
    return QString::number(v, 'f', 1);
}

QString getDeliveryResultsHTML(const vector<DeliveryResult> &results,
                               const vector<Node> &nodes,
                               int warehouseId,
                               const vector<double> &minTravelTimes,
                               const vector<int> &selectedIds)
{
    if (results.empty() && selectedIds.empty())
    {
        return QString("<html><body style='%1'><div style='%2'>No delivery routes found.</div>"
                       "</body></html>")
            .arg(CSS_BODY, CSS_SECTION);
    }

    QString html = QString("<html><body style='%1'>").arg(CSS_BODY);

    // ── Fastest Delivery Routes ──
    html += QString("<div style='margin-bottom: 6px;'><span style='%1'>Fastest Delivery Routes</span></div>")
                .arg(CSS_HEADER);

    html += QString("<div style='margin-bottom: 14px;'>"
                    "<span style='%1'>Warehouse:</span> "
                    "<span style='font-size: 13px; color: %2; font-weight: bold;'>%3</span></div>")
                .arg(CSS_LABEL, S(TEXT))
                .arg(QString::fromStdString(nodes[warehouseId].name));

    // ── Minimum Travel Times (from actual Dijkstra output) ──
    if (!minTravelTimes.empty())
    {
        html += QString("<div style='margin-bottom: 4px;'><span style='%1'>"
                        "Minimum Travel Times</span></div>")
                    .arg(CSS_SUBHEADER);

        html += QString("<table width='100%' cellpadding='0' cellspacing='0'"
                        " style='border-collapse: collapse; margin-bottom: 14px;"
                        " border: 1px solid %1;'>")
                    .arg(S(BORDER));
        html += "<tr>" + tableHeaderCell("Destination") + tableHeaderCell("Minimum Time") + "</tr>";

        bool zebra = false;
        auto addRow = [&](const QString &name, double t, bool isSource)
        {
            QString nameHtml = isSource
                                   ? QString("%1 <span style='color: %2;'>(source)</span>").arg(name, S(TEXT_MUTED))
                                   : name;
            QString timeHtml;
            if (!isSource && t > 1e17)
                timeHtml = QString("<span style='%1'>INF</span>").arg(CSS_INF);
            else
                timeHtml = QString("%1 min").arg(fmt1(t));

            html += "<tr>" + tableCell(nameHtml, zebra) + tableTimeCell(timeHtml, zebra) + "</tr>";
            zebra = !zebra;
        };

        addRow(QString::fromStdString(nodes[warehouseId].name),
               warehouseId < (int)minTravelTimes.size() ? minTravelTimes[warehouseId] : 0.0,
               true);

        if (!selectedIds.empty())
        {
            for (int id : selectedIds)
            {
                if (id < 0 || id >= (int)nodes.size() || id == warehouseId)
                    continue;
                double t = (id < (int)minTravelTimes.size()) ? minTravelTimes[id] : 0.0;
                addRow(QString::fromStdString(nodes[id].name), t, false);
            }
        }
        else
        {
            for (const auto &r : results)
                addRow(QString::fromStdString(nodes[r.nodeId].name),
                       r.nodeId < (int)minTravelTimes.size() ? minTravelTimes[r.nodeId] : r.travelTimeMinutes,
                       false);
        }
        html += "</table>";
    }

    // ── Route Details ──
    if (!results.empty())
    {
        html += QString("<div style='margin-bottom: 6px;'><span style='%1'>Route Details</span></div>")
                    .arg(CSS_SUBHEADER);
    }

    double totalTime = 0.0;
    double totalDist = 0.0;
    double fastestTime = 1e18;
    QString fastestName;

    for (size_t idx = 0; idx < results.size(); idx++)
    {
        const auto &result = results[idx];
        const Node &dest = nodes[result.nodeId];

        html += QString("<div style='%1'><div style='%2'>%3</div>")
                    .arg(CSS_CARD)
                    .arg(QString("font-weight: bold; font-size: 14px; color: %1;").arg(S(TEXT)))
                    .arg(QString::fromStdString(dest.name));

        html += QString("<div style='margin: 5px 0; color: %1; font-size: 12px;'>")
                    .arg(S(TEXT_SOFT));
        for (size_t i = 0; i < result.path.size(); i++)
        {
            html += QString("<span style='color: %1;'>%2</span>")
                        .arg(i == 0 ? S(BLUE) : S(TEXT))
                        .arg(QString::fromStdString(nodes[result.path[i]].name));
            if (i < result.path.size() - 1)
                html += QString(" <span style='color: %1;'>&rarr;</span> ").arg(S(CYAN));
        }
        html += "</div>";

        // Meta row built piece-by-piece (no positional %n traps).
        html += QString("<div style='font-size: 12px;'>"
                        "<span style='%1'>Time:</span> <span style='%2'>%3 min</span>"
                        " &nbsp;|&nbsp; "
                        "<span style='%1'>Distance:</span> <span style='%2'>%4 km</span>"
                        " &nbsp;|&nbsp; "
                        "<span style='%1'>Segments:</span> <span style='%2'>%5</span>"
                        "</div></div>")
                    .arg(CSS_LABEL, CSS_VALUE,
                         fmt1(result.travelTimeMinutes),
                         fmt1(result.distanceKm),
                         QString::number((int)result.path.size() - 1));

        totalTime += result.travelTimeMinutes;
        totalDist += result.distanceKm;

        if (result.travelTimeMinutes < fastestTime)
        {
            fastestTime = result.travelTimeMinutes;
            fastestName = QString::fromStdString(dest.name);
        }
    }

    // ── Optimization Summary ──
    html += QString("<div style='margin-top: 12px; padding: 8px;"
                    " border-top: 2px solid %1; font-size: 12px; color: %2;'>")
                .arg(S(BORDER), S(TEXT_SOFT));

    html += QString("<div style='color: %1; font-weight: bold; margin-bottom: 4px;'>"
                    "Optimization Summary</div>")
                .arg(S(TEXT));
    html += QString("<span style='color: %1;'>Routes calculated:</span> "
                    "<b style='color: %2;'>%3</b><br>")
                .arg(S(TEXT_MUTED), S(TEXT))
                .arg(results.size());
    if (!results.empty())
    {
        html += QString("<span style='color: %1;'>Fastest delivery:</span> "
                        "<b style='color: %2;'>%3</b> (%4 min)<br>")
                    .arg(S(TEXT_MUTED), S(TEXT), fastestName, fmt1(fastestTime));
    }
    html += QString("<span style='color: %1;'>Total network distance:</span> "
                    "<b style='color: %2;'>%3 km</b><br>"
                    "<span style='color: %1;'>Delivery points:</span> "
                    "<b style='color: %2;'>%4</b></div>")
                .arg(S(TEXT_MUTED), S(TEXT), fmt1(totalDist))
                .arg(results.size());

    html += QString("<div style='margin-top: 8px; padding: 6px; background-color: %1;"
                    " border-radius: 4px; font-size: 11px; color: %2;'>"
                    "Data Mode: <b style='color: %3;'>Simulated Road Network</b><br>"
                    "Optimization: <b style='color: %3;'>Minimum Total Travel Time</b></div>")
                .arg(S(BG_PANEL), S(TEXT_MUTED), S(BLUE));

    html += "</body></html>";
    return html;
}

QString getRouteExplanationHTML(const DeliveryResult &result,
                                const vector<Node> &nodes,
                                const vector<vector<Edge>> &graph,
                                int warehouseId)
{
    QString html = QString("<html><body style='%1'>").arg(CSS_BODY);

    html += QString("<div style='margin-bottom: 8px;'><span style='%1'>Route Explanation</span></div>")
                .arg(CSS_HEADER);

    html += QString("<div style='margin-bottom: 12px; color: %1;'>"
                    "<span style='%2'>Warehouse:</span> "
                    "<span style='color: %1; font-weight: bold;'>%3</span><br>"
                    "<span style='%2'>Destination:</span> "
                    "<span style='color: %1; font-weight: bold;'>%4</span></div>")
                .arg(S(TEXT), CSS_LABEL)
                .arg(QString::fromStdString(nodes[warehouseId].name))
                .arg(QString::fromStdString(nodes[result.nodeId].name));

    for (size_t i = 0; i < result.path.size(); i++)
    {
        const Node &node = nodes[result.path[i]];
        QString nodeStyle;
        if (node.type == NodeType::Warehouse)
            nodeStyle = QString("color: %1; font-weight: bold; font-size: 14px;").arg(S(BLUE));
        else if (node.type == NodeType::DeliveryPoint)
            nodeStyle = QString("color: %1; font-weight: bold; font-size: 14px;").arg(S(TEXT));
        else
            nodeStyle = QString("color: %1; font-size: 13px;").arg(S(TEXT_SOFT));

        html += QString("<div style='padding: 4px 0 4px %1px;'><span style='%2'>%3</span></div>")
                    .arg(i * 10)
                    .arg(nodeStyle)
                    .arg(QString::fromStdString(node.name));

        if (i < result.path.size() - 1)
        {
            double edgeTime = findEdgeTime(graph, result.path[i], result.path[i + 1]);
            double edgeDist = findEdgeDist(graph, result.path[i], result.path[i + 1]);
            html += QString("<div style='padding: 2px 0 2px %1px; color: %2; font-weight: bold;'>"
                            "&darr; %3 min (%4 km)</div>")
                        .arg((i + 1) * 10 - 5)
                        .arg(S(GREEN), fmt1(edgeTime), fmt1(edgeDist));
        }
    }

    html += QString("<div style='margin-top: 10px; padding-top: 8px;"
                    " border-top: 2px solid %1;'>")
                .arg(S(BORDER));

    html += QString("<div style='%1'>"
                    "<span style='color: %2;'>Total Travel Time:</span> "
                    "<b style='color: %3;'>%4 min</b><br>"
                    "<span style='color: %2;'>Total Distance:</span> "
                    "<b style='color: %3;'>%5 km</b><br>"
                    "<span style='color: %2;'>Road Segments:</span> "
                    "<b style='color: %3;'>%6</b><br>"
                    "<span style='color: %2;'>Algorithm:</span> "
                    "<b style='color: %3;'>Dijkstra</b><br>"
                    "<span style='color: %2;'>Optimization:</span> "
                    "<b style='color: %3;'>Minimum travel time</b></div>")
                .arg(CSS_GREEN_BOX, S(TEXT_MUTED), S(TEXT),
                     fmt1(result.travelTimeMinutes), fmt1(result.distanceKm),
                     QString::number(result.path.size() - 1));

    html += QString("<div style='margin-top: 8px; padding: 8px; background-color: %1;"
                    " border-radius: 4px; font-size: 12px; color: %2;'>"
                    "Dijkstra selected this route because it has the minimum accumulated "
                    "travel time among all available paths from the warehouse. "
                    "A shorter physical distance may have a longer travel time due to "
                    "varying road conditions and speeds.</div>")
                .arg(S(BG_PANEL), S(TEXT_SOFT));

    html += "</div></body></html>";
    return html;
}

QString getStepInfoHTML(int currentStep, int totalSteps,
                        const string &description,
                        const vector<double> &minTravelTimes,
                        const vector<Node> &nodes,
                        const vector<int> &pqNodeIds,
                        const vector<double> &pqTimes,
                        const vector<bool> &visited)
{
    QString html = QString("<html><body style='%1'>").arg(CSS_BODY);

    html += QString("<div style='%1'>Step %2 / %3 &nbsp; <span style='color: %4; "
                    "font-weight: bold;'>Optimization: Minimum Travel Time</span></div>")
                .arg(CSS_SECTION)
                .arg(currentStep)
                .arg(totalSteps)
                .arg(S(BLUE));

    html += QString("<div style='%1'><b style='color: %2;'>Current Step:</b><br>"
                    "<span style='color: %3;'>%4</span></div>")
                .arg(CSS_SECTION, S(TEXT), S(TEXT_SOFT))
                .arg(QString::fromStdString(description));

    // Priority Queue
    html += QString("<div style='%1'><span style='color: %2; font-weight: bold;'>"
                    "Priority Queue (min-heap by travel time):</span><br>")
                .arg(CSS_SECTION, S(CYAN));
    if (pqNodeIds.empty())
    {
        html += QString("<span style='color: %1;'>[empty]</span>").arg(S(TEXT_MUTED));
    }
    else
    {
        html += QString("<span style='color: %1;'>[</span>").arg(S(TEXT_SOFT));
        for (size_t i = 0; i < pqNodeIds.size() && i < 10; i++)
        {
            if (i > 0) html += ", ";
            QString name = QString::fromStdString(nodes[pqNodeIds[i]].name);
            if (name.length() > 12) name = name.left(10) + "..";
            html += QString("<span style='color: %1;'>%2</span>"
                            "<span style='color: %3;'>(%4)</span>")
                        .arg(S(TEXT), name, S(TEXT_MUTED), fmt1(pqTimes[i]));
        }
        if (pqNodeIds.size() > 10)
            html += ", ...";
        html += QString("<span style='color: %1;'>]</span>").arg(S(TEXT_SOFT));
    }
    html += "</div>";

    // Visited nodes
    html += QString("<div style='%1'><span style='color: %2; font-weight: bold;'>Finalized:</span> ")
                .arg(CSS_SECTION, S(TEXT));
    bool first = true;
    for (size_t i = 0; i < visited.size(); i++)
    {
        if (visited[i])
        {
            if (!first) html += ", ";
            html += QString("<span style='color: %1;'>%2</span>")
                        .arg(S(TEXT_SOFT))
                        .arg(QString::fromStdString(nodes[i].name));
            first = false;
        }
    }
    if (first) html += QString("<span style='color: %1;'>none</span>").arg(S(TEXT_MUTED));
    html += "</div>";

    // Minimum travel times
    html += QString("<div style='%1'><span style='color: %2; font-weight: bold;'>"
                    "Minimum Travel Times:</span><br>")
                .arg(CSS_SECTION, S(GREEN));
    for (size_t i = 0; i < minTravelTimes.size() && i < nodes.size(); i++)
    {
        QString tStr;
        if (minTravelTimes[i] > 1e17)
            tStr = QString("<span style='%1'>INF</span>").arg(CSS_INF);
        else
            tStr = QString("<span style='color: %1; font-weight: bold;'>%2 min</span>")
                       .arg(S(TEXT), fmt1(minTravelTimes[i]));

        QString nameStr = QString::fromStdString(nodes[i].name);
        if (nameStr.length() > 18)
            nameStr = nameStr.left(16) + "..";

        html += QString("<span style='color: %1;'>%2:</span> %3 &nbsp;&nbsp;")
                    .arg(S(TEXT_MUTED), nameStr, tStr);
        if ((i + 1) % 3 == 0) html += "<br>";
    }
    html += "</div>";

    // Progress bar
    int pct = (totalSteps > 0) ? (currentStep * 100 / totalSteps) : 0;
    html += QString("<div style='%1'><span style='color: %2;'>Progress:</span> "
                    "<span style='color: %3; font-weight: bold;'>%4%</span><br>"
                    "<div style='background-color: %5; border-radius: 4px; height: 14px;"
                    " margin-top: 4px;'>"
                    "<div style='background-color: %6; height: 14px; border-radius: 4px;"
                    " width: %7%;'></div>"
                    "</div></div>")
                .arg(CSS_SECTION, S(TEXT_MUTED), S(TEXT))
                .arg(pct)
                .arg(S(BG_CODE), S(BLUE_DEEP))
                .arg(pct);

    html += "</body></html>";
    return html;
}
