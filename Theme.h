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

inline constexpr const char *BORDER     = "#334155"; // hairline borders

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

// Graph item colors (kept in sync with the legend)
inline QColor edgeNormal()              { return QColor(0x3E4F66); }
inline QColor edgeRelaxed()             { return QColor(0xEF4444); }
inline QColor edgeFinal()               { return QColor(0x10B981); }
inline QColor nodeCurrent()             { return QColor(0x3B82F6); }
inline QColor nodeChecking()            { return QColor(0xF59E0B); }
inline QColor nodeVisitedRing()         { return QColor(0x94A3B8); }
inline QColor nodeVisitedFill()         { return QColor(0x475569); }
// Labels sit directly on the graph canvas: keep them bright and high-contrast.
inline QColor labelDistance()           { return QColor(0xE2E8F0); } // edge "12.3m" values
inline QColor labelJunction()           { return QColor(0xEDF2F7); } // near-white
inline QColor labelDelivery()           { return QColor(0xFFF3C9); } // pale amber-white
inline QColor labelWarehouse()          { return QColor(0xDBEAFE); } // pale blue-white
inline QColor labelInf()                { return QColor(0xFCA5A5); } // readable red
inline QColor halo()                    { return QColor(2, 6, 18, 235); }  // glyph outline
inline QColor labelBackdrop()           { return QColor(5, 10, 25, 212); } // subtle pill
inline QColor legendPanel()             { return QColor(8, 13, 28, 205); }

inline QString qstr(const char *c)      { return QString::fromLatin1(c); }

} // namespace Theme

#endif // THEME_H
