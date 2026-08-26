#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QString>

// Central dark-theme color system.
// Every UI surface (widgets, HTML panels, graph items) must reference these
// constants so contrast stays consistent across Optimize / Results / Learn.
namespace Theme
{
// ── Backgrounds ──
inline constexpr const char *BG         = "#0F172A"; // app background
inline constexpr const char *BG_GRAPH   = "#0B1120"; // graph canvas (slightly deeper)
inline constexpr const char *BG_PANEL   = "#1E293B"; // cards / group boxes
inline constexpr const char *BG_ELEV    = "#273549"; // elevated rows / hover
inline constexpr const char *BG_CODE    = "#111C2E"; // code blocks / pre
inline const QColor bgGraph()           { return QColor(BG_GRAPH); }

// ── Dashboard surfaces ──
inline constexpr const char *BG_SIDEBAR = "#111827"; // sidebar / nav strip
inline constexpr const char *BG_CARD    = "#1A2332"; // metric summary cards
inline constexpr const char *BG_HOVER   = "#1E3A5F"; // interactive hover state
inline constexpr const char *BG_INPUT   = "#0D1520"; // input / combo fields

inline constexpr const char *BORDER     = "#334155"; // hairline borders
inline constexpr const char *BORDER_LIGHT = "#2A3A50"; // subtle panel borders

// ── Text hierarchy ──
inline constexpr const char *TEXT       = "#F1F5F9"; // primary text
inline constexpr const char *TEXT_SOFT  = "#CBD5E1"; // secondary body text
inline constexpr const char *TEXT_MUTED = "#94A3B8"; // muted labels (still readable)

// ── Status / accents ──
inline constexpr const char *BLUE       = "#60A5FA"; // headings, current node
inline constexpr const char *BLUE_DEEP  = "#3B82F6"; // fills, progress chunk
inline constexpr const char *CYAN       = "#22D3EE"; // active info highlights
inline constexpr const char *GREEN      = "#34D399"; // success / final route
inline constexpr const char *ORANGE     = "#FBBF24"; // checking / warnings
inline constexpr const char *RED        = "#F87171"; // errors / INF

// ── Summary card accents ──
inline constexpr const char *CARD_ROUTES = "#3B82F6"; // routes count
inline constexpr const char *CARD_FASTEST = "#10B981"; // fastest delivery
inline constexpr const char *CARD_DISTANCE = "#8B5CF6"; // total distance

// Graph item colors (kept in sync with the legend)
inline QColor edgeNormal()              { return QColor(0x3E4F66); }
inline QColor edgeRelaxed()             { return QColor(0xF87171); }
inline QColor edgeFinal()               { return QColor(0x34D399); }
inline QColor nodeCurrent()             { return QColor(0x60A5FA); }
inline QColor nodeChecking()            { return QColor(0xFBBF24); }
inline QColor nodeVisitedRing()         { return QColor(0xCBD5E1); }
inline QColor nodeVisitedFill()         { return QColor(0x64748B); }
// Labels sit directly on the graph canvas: keep them bright and high-contrast.
inline QColor labelDistance()           { return QColor(0xE2E8F0); } // edge "12.3m" values
inline QColor labelJunction()           { return QColor(0xEDF2F7); } // near-white
inline QColor labelDelivery()           { return QColor(0xFFF3C9); } // pale amber-white
inline QColor labelWarehouse()          { return QColor(0xDBEAFE); } // pale blue-white
inline QColor labelInf()                { return QColor(0xFCA5A5); } // readable red
inline QColor halo()                    { return QColor(2, 6, 18, 235); }  // glyph outline
inline QColor labelBackdrop()           { return QColor(5, 10, 25, 212); } // subtle pill
inline QColor legendPanel()             { return QColor(8, 13, 28, 205); }

// ── Dashboard-specific colors ──
inline QColor sidebarBg()              { return QColor(BG_SIDEBAR); }
inline QColor cardBg()                 { return QColor(BG_CARD); }
inline QColor hoverBg()                { return QColor(BG_HOVER); }
inline QColor inputBg()                { return QColor(BG_INPUT); }
inline QColor borderSubtle()           { return QColor(BORDER_LIGHT); }

// Summary card accent colors
inline QColor cardAccentRoutes()       { return QColor(CARD_ROUTES); }
inline QColor cardAccentFastest()      { return QColor(CARD_FASTEST); }
inline QColor cardAccentDistance()     { return QColor(CARD_DISTANCE); }

inline QString qstr(const char *c)      { return QString::fromLatin1(c); }

} // namespace Theme

#endif // THEME_H
