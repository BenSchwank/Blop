// Lucide icons (ISC license) — sources pinned to lucide-icons/lucide tag
// 1.89.0 (third_party/lucide/LICENSE). Only the SVG element subset the
// icons use is embedded here: path d / circle / ellipse / rect(+rx/ry) /
// line / polyline / polygon, rendered as ONE stroked QPainterPath
// (2-unit pen, round caps/joins) so overlaps never double-darken.

#include "lucideicons.h"

#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QStringList>
#include <QtMath>
#include <cmath>

namespace {

struct LucideIcon {
  const char *name;
  const char *const *elements; // SVG element strings, 24×24 grid
};

// clang-format off
const char *const kArrowUpRight[] = {
    "<path d=\"M7 7h10v10\" />", "<path d=\"M7 17 17 7\" />", nullptr};
const char *const kChartSpline[] = {
    "<path d=\"M3 3v16a2 2 0 0 0 2 2h16\" />",
    "<path d=\"M7 16c.5-2 1.5-7 4-7 2 0 2 3 4 3 2.5 0 4.5-5 5-7\" />",
    nullptr};
const char *const kCircle[] = {
    "<circle cx=\"12\" cy=\"12\" r=\"10\" />", nullptr};
const char *const kEllipsis[] = {
    "<circle cx=\"12\" cy=\"12\" r=\"1\" />",
    "<circle cx=\"19\" cy=\"12\" r=\"1\" />",
    "<circle cx=\"5\" cy=\"12\" r=\"1\" />", nullptr};
const char *const kEllipsisVertical[] = {
    "<circle cx=\"12\" cy=\"12\" r=\"1\" />",
    "<circle cx=\"12\" cy=\"5\" r=\"1\" />",
    "<circle cx=\"12\" cy=\"19\" r=\"1\" />", nullptr};
const char *const kEraser[] = {
    "<path d=\"M21 21H8a2 2 0 0 1-1.42-.587l-3.994-3.999a2 2 0 0 1 0-2.828l10-10a2 2 0 0 1 2.829 0l5.999 6a2 2 0 0 1 0 2.828L12.834 21\" />",
    "<path d=\"m5.082 11.09 8.828 8.828\" />", nullptr};
const char *const kFile[] = {
    "<path d=\"M6 22a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h8a2.4 2.4 0 0 1 1.704.706l3.588 3.588A2.4 2.4 0 0 1 20 8v12a2 2 0 0 1-2 2z\" />",
    "<path d=\"M14 2v5a1 1 0 0 0 1 1h5\" />", nullptr};
const char *const kHand[] = {
    "<path d=\"M18 11V6a2 2 0 0 0-2-2 2 2 0 0 0-2 2\" />",
    "<path d=\"M14 10V4a2 2 0 0 0-2-2 2 2 0 0 0-2 2v2\" />",
    "<path d=\"M10 10.5V6a2 2 0 0 0-2-2 2 2 0 0 0-2 2v8\" />",
    "<path d=\"M18 8a2 2 0 1 1 4 0v6a8 8 0 0 1-8 8h-2c-2.8 0-4.5-.86-5.99-2.34l-3.6-3.6a2 2 0 0 1 2.83-2.82L7 15\" />",
    nullptr};
const char *const kHighlighter[] = {
    "<path d=\"m9 11-6 6v3h9l3-3\" />",
    "<path d=\"m22 12-4.6 4.6a2 2 0 0 1-2.8 0l-5.2-5.2a2 2 0 0 1 0-2.8L14 4\" />",
    nullptr};
const char *const kImage[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" ry=\"2\" />",
    "<circle cx=\"9\" cy=\"9\" r=\"2\" />",
    "<path d=\"m21 15-3.086-3.086a2 2 0 0 0-2.828 0L6 21\" />", nullptr};
const char *const kLasso[] = {
    "<path d=\"M3.704 14.467a10 8 0 1 1 3.115 2.375\" />",
    "<path d=\"M7 22a5 5 0 0 1-2-3.994\" />",
    "<circle cx=\"5\" cy=\"16\" r=\"2\" />", nullptr};
const char *const kMoveHorizontal[] = {
    "<path d=\"m18 8 4 4-4 4\" />", "<path d=\"M2 12h20\" />",
    "<path d=\"m6 8-4 4 4 4\" />", nullptr};
const char *const kPen[] = {
    "<path d=\"M21.174 6.812a1 1 0 0 0-3.986-3.987L3.842 16.174a2 2 0 0 0-.5.83l-1.321 4.352a.5.5 0 0 0 .623.622l4.353-1.32a2 2 0 0 0 .83-.497z\" />",
    nullptr};
const char *const kPencil[] = {
    "<path d=\"M21.174 6.812a1 1 0 0 0-3.986-3.987L3.842 16.174a2 2 0 0 0-.5.83l-1.321 4.352a.5.5 0 0 0 .623.622l4.353-1.32a2 2 0 0 0 .83-.497z\" />",
    "<path d=\"m15 5 4 4\" />", nullptr};
const char *const kPi[] = {
    "<line x1=\"9\" x2=\"9\" y1=\"4\" y2=\"20\" />",
    "<path d=\"M4 7c0-1.7 1.3-3 3-3h13\" />",
    "<path d=\"M18 20c-1.7 0-3-1.3-3-3V4\" />", nullptr};
const char *const kPlus[] = {
    "<path d=\"M5 12h14\" />", "<path d=\"M12 5v14\" />", nullptr};
// lucide "quote" (1.89.0)
const char *const kQuote[] = {
    "<path d=\"M16 3a2 2 0 0 0-2 2v6a2 2 0 0 0 2 2 1 1 0 0 1 1 1v1a2 2 0 0 1-2 2 1 1 0 0 0-1 1v2a1 1 0 0 0 1 1 6 6 0 0 0 6-6V5a2 2 0 0 0-2-2z\" />",
    "<path d=\"M5 3a2 2 0 0 0-2 2v6a2 2 0 0 0 2 2 1 1 0 0 1 1 1v1a2 2 0 0 1-2 2 1 1 0 0 0-1 1v2a1 1 0 0 0 1 1 6 6 0 0 0 6-6V5a2 2 0 0 0-2-2z\" />",
    nullptr};
const char *const kRedo2[] = {
    "<path d=\"m15 14 5-5-5-5\" />",
    "<path d=\"M20 9H9.5A5.5 5.5 0 0 0 4 14.5 5.5 5.5 0 0 0 9.5 20H13\" />",
    nullptr};
const char *const kRuler[] = {
    "<path d=\"M21.3 15.3a2.4 2.4 0 0 1 0 3.4l-2.6 2.6a2.4 2.4 0 0 1-3.4 0L2.7 8.7a2.41 2.41 0 0 1 0-3.4l2.6-2.6a2.41 2.41 0 0 1 3.4 0Z\" />",
    "<path d=\"m14.5 12.5 2-2\" />", "<path d=\"m11.5 9.5 2-2\" />",
    "<path d=\"m8.5 6.5 2-2\" />", "<path d=\"m17.5 15.5 2-2\" />", nullptr};
const char *const kShapes[] = {
    "<path d=\"M8.3 10a.7.7 0 0 1-.626-1.079L11.4 3a.7.7 0 0 1 1.198-.043L16.3 8.9a.7.7 0 0 1-.572 1.1Z\" />",
    "<rect x=\"3\" y=\"14\" width=\"7\" height=\"7\" rx=\"1\" />",
    "<circle cx=\"17.5\" cy=\"17.5\" r=\"3.5\" />", nullptr};
const char *const kSigma[] = {
    "<path d=\"M18 7V5a1 1 0 0 0-1-1H6.5a.5.5 0 0 0-.4.8l4.5 6a2 2 0 0 1 0 2.4l-4.5 6a.5.5 0 0 0 .4.8H17a1 1 0 0 0 1-1v-2\" />",
    nullptr};
const char *const kSlidersHorizontal[] = {
    "<path d=\"M10 5H3\" />", "<path d=\"M12 19H3\" />",
    "<path d=\"M14 3v4\" />", "<path d=\"M16 17v4\" />",
    "<path d=\"M21 12h-9\" />", "<path d=\"M21 19h-5\" />",
    "<path d=\"M21 5h-7\" />", "<path d=\"M8 10v4\" />",
    "<path d=\"M8 12H3\" />", nullptr};
const char *const kSquareDashed[] = {
    "<path d=\"M5 3a2 2 0 0 0-2 2\" />", "<path d=\"M19 3a2 2 0 0 1 2 2\" />",
    "<path d=\"M21 19a2 2 0 0 1-2 2\" />", "<path d=\"M5 21a2 2 0 0 1-2-2\" />",
    "<path d=\"M9 3h1\" />", "<path d=\"M9 21h1\" />",
    "<path d=\"M14 3h1\" />", "<path d=\"M14 21h1\" />",
    "<path d=\"M3 9v1\" />", "<path d=\"M21 9v1\" />",
    "<path d=\"M3 14v1\" />", "<path d=\"M21 14v1\" />", nullptr};
const char *const kSquare[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" />", nullptr};
const char *const kStickyNote[] = {
    "<path d=\"M21 9a2.4 2.4 0 0 0-.706-1.706l-3.588-3.588A2.4 2.4 0 0 0 15 3H5a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2z\" />",
    "<path d=\"M15 3v5a1 1 0 0 0 1 1h5\" />", nullptr};
// lucide "trash" (alias at 1.89.0: trash-2).
const char *const kTrash[] = {
    "<path d=\"M10 11v6\" />", "<path d=\"M14 11v6\" />",
    "<path d=\"M19 6v14a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V6\" />",
    "<path d=\"M3 6h18\" />",
    "<path d=\"M8 6V4a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v2\" />", nullptr};
const char *const kTriangleRight[] = {
    "<path d=\"M22 18a2 2 0 0 1-2 2H3c-1.1 0-1.3-.6-.4-1.3L20.4 4.3c.9-.7 1.6-.4 1.6.7Z\" />",
    nullptr};
const char *const kType[] = {
    "<path d=\"M12 4v16\" />", "<path d=\"M4 7V5a1 1 0 0 1 1-1h14a1 1 0 0 1 1 1v2\" />",
    "<path d=\"M9 20h6\" />", nullptr};
const char *const kUndo2[] = {
    "<path d=\"M9 14 4 9l5-5\" />",
    "<path d=\"M4 9h10.5a5.5 5.5 0 0 1 5.5 5.5 5.5 5.5 0 0 1-5.5 5.5H11\" />",
    nullptr};
const char *const kWandSparkles[] = {
    "<path d=\"m21.64 3.64-1.28-1.28a1.21 1.21 0 0 0-1.72 0L2.36 18.64a1.21 1.21 0 0 0 0 1.72l1.28 1.28a1.2 1.2 0 0 0 1.72 0L21.64 5.36a1.2 1.2 0 0 0 0-1.72\" />",
    "<path d=\"m14 7 3 3\" />", "<path d=\"M5 6v4\" />",
    "<path d=\"M19 14v4\" />", "<path d=\"M10 2v2\" />",
    "<path d=\"M7 8H3\" />", "<path d=\"M21 16h-4\" />",
    "<path d=\"M11 3H9\" />", nullptr};
const char *const kZoomIn[] = {
    "<circle cx=\"11\" cy=\"11\" r=\"8\" />",
    "<line x1=\"21\" x2=\"16.65\" y1=\"21\" y2=\"16.65\" />",
    "<line x1=\"11\" x2=\"11\" y1=\"8\" y2=\"14\" />",
    "<line x1=\"8\" x2=\"14\" y1=\"11\" y2=\"11\" />", nullptr};
const char *const kZoomOut[] = {
    "<circle cx=\"11\" cy=\"11\" r=\"8\" />",
    "<line x1=\"21\" x2=\"16.65\" y1=\"21\" y2=\"16.65\" />",
    "<line x1=\"8\" x2=\"14\" y1=\"11\" y2=\"11\" />", nullptr};

// Chrome icons (app shell / dashboard / library chrome) — same pinned tag.
const char *const kArrowLeft[] = {
    "<path d=\"m12 19-7-7 7-7\" />", "<path d=\"M19 12H5\" />", nullptr};
const char *const kBell[] = {
    "<path d=\"M10.268 21a2 2 0 0 0 3.464 0\" />",
    "<path d=\"M3.262 15.326A1 1 0 0 0 4 17h16a1 1 0 0 0 .74-1.673C19.41 13.956 18 12.499 18 8A6 6 0 0 0 6 8c0 4.499-1.411 5.956-2.738 7.326\" />",
    nullptr};
const char *const kBookmark[] = {
    "<path d=\"M17 3a2 2 0 0 1 2 2v15a1 1 0 0 1-1.496.868l-4.512-2.578a2 2 0 0 0-1.984 0l-4.512 2.578A1 1 0 0 1 5 20V5a2 2 0 0 1 2-2z\" />",
    nullptr};
const char *const kBookmarkCheck[] = {
    "<path d=\"M17 3a2 2 0 0 1 2 2v15a1 1 0 0 1-1.496.868l-4.512-2.578a2 2 0 0 0-1.984 0l-4.512 2.578A1 1 0 0 1 5 20V5a2 2 0 0 1 2-2z\" />",
    "<path d=\"m9 10 2 2 4-4\" />", nullptr};
const char *const kCalendar[] = {
    "<path d=\"M8 2v3\" />", "<path d=\"M16 2v3\" />",
    "<rect x=\"3\" y=\"3\" width=\"18\" height=\"18\" rx=\"2\" />",
    "<path d=\"M3 9h18\" />", nullptr};
const char *const kChevronDown[] = {
    "<path d=\"m6 9 6 6 6-6\" />", nullptr};
const char *const kChevronLeft[] = {
    "<path d=\"m15 18-6-6 6-6\" />", nullptr};
const char *const kChevronRight[] = {
    "<path d=\"m9 18 6-6-6-6\" />", nullptr};
const char *const kChevronUp[] = {
    "<path d=\"m18 15-6-6-6 6\" />", nullptr};
const char *const kChevronsLeft[] = {
    "<path d=\"m11 17-5-5 5-5\" />", "<path d=\"m18 17-5-5 5-5\" />",
    nullptr};
// lucide "circle-question-mark" (aliases at 1.89.0: help-circle, circle-help).
const char *const kCircleQuestionMark[] = {
    "<circle cx=\"12\" cy=\"12\" r=\"10\" />",
    "<path d=\"M9 9.5a3 2.5 0 0 1 6 0c0 2-2 2-3 3.5\" />",
    "<path d=\"M12 17h.01\" />", nullptr};
const char *const kClock[] = {
    "<circle cx=\"12\" cy=\"12\" r=\"10\" />", "<path d=\"M12 6v6l4 2\" />",
    nullptr};
const char *const kCloud[] = {
    "<path d=\"M17.5 19H9a7 7 0 1 1 6.71-9h1.79a4.5 4.5 0 1 1 0 9\" />",
    nullptr};
// lucide "code" (1.89.0)
const char *const kCode[] = {
    "<path d=\"m16 18 6-6-6-6\" />", "<path d=\"m8 6-6 6 6 6\" />", nullptr};
const char *const kFiles[] = {
    "<path d=\"M15 2h-4a2 2 0 0 0-2 2v11a2 2 0 0 0 2 2h8a2 2 0 0 0 2-2V8\" />",
    "<path d=\"M16.706 2.706A2.4 2.4 0 0 0 15 2v5a1 1 0 0 0 1 1h5a2.4 2.4 0 0 0-.706-1.706z\" />",
    "<path d=\"M5 7a2 2 0 0 0-2 2v11a2 2 0 0 0 2 2h8a2 2 0 0 0 1.732-1\" />",
    nullptr};
const char *const kFolder[] = {
    "<path d=\"M20 20a2 2 0 0 0 2-2V8a2 2 0 0 0-2-2h-7.9a2 2 0 0 1-1.69-.9L9.6 3.9A2 2 0 0 0 7.93 3H4a2 2 0 0 0-2 2v13a2 2 0 0 0 2 2Z\" />",
    nullptr};
// lucide "heading-1"/"heading-2" (1.89.0)
const char *const kHeading1[] = {
    "<path d=\"M4 12h8\" />", "<path d=\"M4 18V6\" />",
    "<path d=\"M12 18V6\" />", "<path d=\"m17 12 3-2v8\" />", nullptr};
const char *const kHeading2[] = {
    "<path d=\"M4 12h8\" />", "<path d=\"M4 18V6\" />",
    "<path d=\"M12 18V6\" />",
    "<path d=\"M21 18h-4c0-4 4-3 4-6 0-1.5-2-2.5-4-1\" />", nullptr};
const char *const kHeading3[] = {
    "<path d=\"M4 12h8\" />", "<path d=\"M4 18V6\" />",
    "<path d=\"M12 18V6\" />",
    "<path d=\"M17.5 10.5c1.7-1 3.5 0 3.5 1.5a2 2 0 0 1-2 2\" />",
    "<path d=\"M17 17.5c2 1.5 4 .3 4-1.5a2 2 0 0 0-2-2\" />", nullptr};
const char *const kMinus[] = {"<path d=\"M5 12h14\" />", nullptr};
const char *const kInfinity[] = {
    "<path d=\"M12 12c-2-2.67-4-4-6-4a4 4 0 1 0 0 8c2 0 4-1.33 6-4Zm0 "
    "0c2 2.67 4 4 6 4a4 4 0 0 0 0-8c-2 0-4 1.33-6 4Z\" />",
    nullptr};
const char *const kListOrdered[] = {
    "<line x1=\"10\" x2=\"21\" y1=\"6\" y2=\"6\" />",
    "<line x1=\"10\" x2=\"21\" y1=\"12\" y2=\"12\" />",
    "<line x1=\"10\" x2=\"21\" y1=\"18\" y2=\"18\" />",
    "<path d=\"M4 6h1v4\" />", "<path d=\"M4 10h2\" />",
    "<path d=\"M6 18H4c0-1 2-2 2-3s-1-1.5-2-1\" />", nullptr};
const char *const kArrowUp[] = {
    "<path d=\"m5 12 7-7 7 7\" />", "<path d=\"M12 19V5\" />", nullptr};
const char *const kArrowDown[] = {
    "<path d=\"M12 5v14\" />", "<path d=\"m19 12-7 7-7-7\" />", nullptr};
const char *const kHouse[] = {
    "<path d=\"M15 21v-8a1 1 0 0 0-1-1h-4a1 1 0 0 0-1 1v8\" />",
    "<path d=\"M3 10a2 2 0 0 1 .709-1.528l7-6a2 2 0 0 1 2.582 0l7 6A2 2 0 0 1 21 10v9a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z\" />",
    nullptr};
const char *const kLayers[] = {
    "<path d=\"M12.83 2.18a2 2 0 0 0-1.66 0L2.6 6.08a1 1 0 0 0 0 1.83l8.58 3.91a2 2 0 0 0 1.66 0l8.58-3.9a1 1 0 0 0 0-1.83z\" />",
    "<path d=\"M2 12a1 1 0 0 0 .58.91l8.6 3.91a2 2 0 0 0 1.65 0l8.58-3.9A1 1 0 0 0 22 12\" />",
    "<path d=\"M2 17a1 1 0 0 0 .58.91l8.6 3.91a2 2 0 0 0 1.65 0l8.58-3.9A1 1 0 0 0 22 17\" />",
    nullptr};
const char *const kLayoutGrid[] = {
    "<rect width=\"7\" height=\"7\" x=\"3\" y=\"3\" rx=\"1\" />",
    "<rect width=\"7\" height=\"7\" x=\"14\" y=\"3\" rx=\"1\" />",
    "<rect width=\"7\" height=\"7\" x=\"14\" y=\"14\" rx=\"1\" />",
    "<rect width=\"7\" height=\"7\" x=\"3\" y=\"14\" rx=\"1\" />", nullptr};
const char *const kLibraryBig[] = {
    "<rect width=\"8\" height=\"18\" x=\"3\" y=\"3\" rx=\"1\" />",
    "<path d=\"M7 3v18\" />",
    "<path d=\"M20.4 18.9c.2.5-.1 1.1-.6 1.3l-1.9.7c-.5.2-1.1-.1-1.3-.6L11.1 5.1c-.2-.5.1-1.1.6-1.3l1.9-.7c.5-.2 1.1.1 1.3.6Z\" />",
    nullptr};
const char *const kList[] = {
    "<path d=\"M3 5h.01\" />", "<path d=\"M3 12h.01\" />",
    "<path d=\"M3 19h.01\" />", "<path d=\"M8 5h13\" />",
    "<path d=\"M8 12h13\" />", "<path d=\"M8 19h13\" />", nullptr};
// lucide "list-todo" (1.89.0)
const char *const kListTodo[] = {
    "<path d=\"M13 5h8\" />", "<path d=\"M13 12h8\" />",
    "<path d=\"M13 19h8\" />", "<path d=\"m3 17 2 2 4-4\" />",
    "<rect x=\"3\" y=\"4\" width=\"6\" height=\"6\" rx=\"1\" />", nullptr};
const char *const kMenu[] = {
    "<path d=\"M4 5h16\" />", "<path d=\"M4 12h16\" />",
    "<path d=\"M4 19h16\" />", nullptr};
const char *const kMessageCircle[] = {
    "<path d=\"M2.992 16.342a2 2 0 0 1 .094 1.167l-1.065 3.29a1 1 0 0 0 1.236 1.168l3.413-.998a2 2 0 0 1 1.099.092 10 10 0 1 0-4.777-4.719\" />",
    nullptr};
const char *const kMonitorSmartphone[] = {
    "<path d=\"M10 14v4\" />",
    "<path d=\"M18 5a2 2 0 0 0-2-2H4a2 2 0 0 0-2 2v7a2 2 0 0 0 2 2h7\" />",
    "<path d=\"M7 18h4\" />",
    "<rect x=\"15\" y=\"9\" width=\"7\" height=\"12\" rx=\"2\" />", nullptr};
const char *const kNetwork[] = {
    "<rect x=\"16\" y=\"16\" width=\"6\" height=\"6\" rx=\"1\" />",
    "<rect x=\"2\" y=\"16\" width=\"6\" height=\"6\" rx=\"1\" />",
    "<rect x=\"9\" y=\"2\" width=\"6\" height=\"6\" rx=\"1\" />",
    "<path d=\"M5 16v-3a1 1 0 0 1 1-1h12a1 1 0 0 1 1 1v3\" />",
    "<path d=\"M12 12V8\" />", nullptr};
const char *const kNotebookPen[] = {
    "<path d=\"M13.4 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-7.4\" />",
    "<path d=\"M2 6h4\" />", "<path d=\"M2 10h4\" />",
    "<path d=\"M2 14h4\" />", "<path d=\"M2 18h4\" />",
    "<path d=\"M21.378 5.626a1 1 0 1 0-3.004-3.004l-5.01 5.012a2 2 0 0 0-.506.854l-.837 2.87a.5.5 0 0 0 .62.62l2.87-.837a2 2 0 0 0 .854-.506z\" />",
    nullptr};
const char *const kPaintbrush[] = {
    "<path d=\"m14.622 17.897-10.68-2.913\" />",
    "<path d=\"M18.376 2.622a1 1 0 1 1 3.002 3.002L17.36 9.643a.5.5 0 0 0 0 .707l.944.944a2.41 2.41 0 0 1 0 3.408l-.944.944a.5.5 0 0 1-.707 0L8.354 7.348a.5.5 0 0 1 0-.707l.944-.944a2.41 2.41 0 0 1 3.408 0l.944.944a.5.5 0 0 0 .707 0z\" />",
    "<path d=\"M9 8c-1.804 2.71-3.97 3.46-6.583 3.948a.507.507 0 0 0-.302.819l7.32 8.883a1 1 0 0 0 1.185.204C12.735 20.405 16 16.792 16 15\" />",
    nullptr};
const char *const kPalette[] = {
    "<path d=\"M12 22a1 1 0 0 1 0-20 10 9 0 0 1 10 9 5 5 0 0 1-5 5h-2.25a1.75 1.75 0 0 0-1.4 2.8l.3.4a1.75 1.75 0 0 1-1.4 2.8z\" />",
    "<circle cx=\"13.5\" cy=\"6.5\" r=\".5\" fill=\"currentColor\" />",
    "<circle cx=\"17.5\" cy=\"10.5\" r=\".5\" fill=\"currentColor\" />",
    "<circle cx=\"6.5\" cy=\"12.5\" r=\".5\" fill=\"currentColor\" />",
    "<circle cx=\"8.5\" cy=\"7.5\" r=\".5\" fill=\"currentColor\" />", nullptr};
const char *const kPanelLeft[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" />",
    "<path d=\"M9 3v18\" />", nullptr};
const char *const kPanelRight[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" />",
    "<path d=\"M15 3v18\" />", nullptr};
const char *const kPanelTop[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" />",
    "<path d=\"M3 9h18\" />", nullptr};
const char *const kPictureInPicture2[] = {
    "<path d=\"M21 9V6a2 2 0 0 0-2-2H4a2 2 0 0 0-2 2v10c0 1.1.9 2 2 2h4\" />",
    "<rect width=\"10\" height=\"7\" x=\"12\" y=\"13\" rx=\"2\" />", nullptr};
// lucide "rotate-ccw-clock" (alias at 1.89.0: history).
const char *const kRotateCcwClock[] = {
    "<path d=\"M3 12a9 9 0 1 0 9-9 9.75 9.75 0 0 0-6.74 2.74L3 8\" />",
    "<path d=\"M3 3v5h5\" />",
    "<path d=\"M12 7v5l4 2\" />", nullptr};
const char *const kRows3[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" />",
    "<path d=\"M21 9H3\" />", "<path d=\"M21 15H3\" />", nullptr};
const char *const kSave[] = {
    "<path d=\"M15.2 3a2 2 0 0 1 1.4.6l3.8 3.8a2 2 0 0 1 .6 1.4V19a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2z\" />",
    "<path d=\"M17 21v-7a1 1 0 0 0-1-1H8a1 1 0 0 0-1 1v7\" />",
    "<path d=\"M7 3v4a1 1 0 0 0 1 1h7\" />", nullptr};
const char *const kSearch[] = {
    "<path d=\"m21 21-4.34-4.34\" />",
    "<circle cx=\"11\" cy=\"11\" r=\"8\" />", nullptr};
const char *const kSettings[] = {
    "<path d=\"M9.671 4.136a2.34 2.34 0 0 1 4.659 0 2.34 2.34 0 0 0 3.319 1.915 2.34 2.34 0 0 1 2.33 4.033 2.34 2.34 0 0 0 0 3.831 2.34 2.34 0 0 1-2.33 4.033 2.34 2.34 0 0 0-3.319 1.915 2.34 2.34 0 0 1-4.659 0 2.34 2.34 0 0 0-3.32-1.915 2.34 2.34 0 0 1-2.33-4.033 2.34 2.34 0 0 0 0-3.831A2.34 2.34 0 0 1 6.35 6.051a2.34 2.34 0 0 0 3.319-1.915\" />",
    "<circle cx=\"12\" cy=\"12\" r=\"3\" />", nullptr};
const char *const kSquarePen[] = {
    "<path d=\"M12 3H5a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2v-7\" />",
    "<path d=\"M18.375 2.625a1 1 0 0 1 3 3l-9.013 9.014a2 2 0 0 1-.853.505l-2.873.84a.5.5 0 0 1-.62-.62l.84-2.873a2 2 0 0 1 .506-.852z\" />",
    nullptr};
const char *const kStar[] = {
    "<path d=\"M11.525 2.295a.53.53 0 0 1 .95 0l2.31 4.679a2.12 2.12 0 0 0 1.595 1.16l5.166.756a.53.53 0 0 1 .294.904l-3.736 3.638a2.12 2.12 0 0 0-.611 1.878l.882 5.14a.53.53 0 0 1-.771.56l-4.618-2.428a2.12 2.12 0 0 0-1.973 0L6.396 21.01a.53.53 0 0 1-.77-.56l.881-5.139a2.12 2.12 0 0 0-.611-1.879L2.16 9.795a.53.53 0 0 1 .294-.906l5.165-.755a2.12 2.12 0 0 0 1.597-1.16z\" />",
    nullptr};
const char *const kUser[] = {
    "<path d=\"M19 21v-2a4 4 0 0 0-4-4H9a4 4 0 0 0-4 4v2\" />",
    "<circle cx=\"12\" cy=\"7\" r=\"4\" />", nullptr};
const char *const kWaypoints[] = {
    "<path d=\"m10.586 5.414-5.172 5.172\" />",
    "<path d=\"m18.586 13.414-5.172 5.172\" />", "<path d=\"M6 12h12\" />",
    "<circle cx=\"12\" cy=\"20\" r=\"2\" />", "<circle cx=\"12\" cy=\"4\" r=\"2\" />",
    "<circle cx=\"20\" cy=\"12\" r=\"2\" />", "<circle cx=\"4\" cy=\"12\" r=\"2\" />",
    nullptr};
const char *const kX[] = {
    "<path d=\"M18 6 6 18\" />", "<path d=\"m6 6 12 12\" />", nullptr};

// Custom icons authored in Lucide style (24 grid, 2-unit stroke).
const char *const kLine[] = {
    "<line x1=\"7\" y1=\"17\" x2=\"17\" y2=\"7\" />",
    "<circle cx=\"5\" cy=\"19\" r=\"2\" />",
    "<circle cx=\"19\" cy=\"5\" r=\"2\" />", nullptr};
const char *const kAxes[] = {
    "<path d=\"M5 3v16h16\" />",
    "<path d=\"m2 6 3-3 3 3\" />", "<path d=\"m18 16 3 3-3 3\" />", nullptr};
const char *const kSine[] = {
    "<path d=\"M2 12c2.5-7 7.5-7 10 0s7.5 7 10 0\" />", nullptr};

const char *const kArrowUpDown[] = {
    "<path d=\"m21 16-4 4-4-4\" />", "<path d=\"M17 20V4\" />",
    "<path d=\"m3 8 4-4 4 4\" />",   "<path d=\"M7 4v16\" />",
    nullptr};
const char *const kCheck[] = {"<path d=\"M20 6 9 17l-5-5\" />", nullptr};
const char *const kCopy[] = {
    "<rect width=\"14\" height=\"14\" x=\"8\" y=\"8\" rx=\"2\" ry=\"2\" />",
    "<path d=\"M4 16c-1.1 0-2-.9-2-2V4c0-1.1.9-2 2-2h10c1.1 0 2 .9 2 2\" />",
    nullptr};
const char *const kDownload[] = {
    "<path d=\"M12 15V3\" />",
    "<path d=\"M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4\" />",
    "<path d=\"m7 10 5 5 5-5\" />", nullptr};
const char *const kUpload[] = {
    "<path d=\"M12 3v12\" />", "<path d=\"m17 8-5-5-5 5\" />",
    "<path d=\"M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4\" />", nullptr};
const char *const kExternalLink[] = {
    "<path d=\"M15 3h6v6\" />", "<path d=\"M10 14 21 3\" />",
    "<path d=\"M18 13v6a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h6\" />",
    nullptr};
const char *const kEye[] = {
    "<path d=\"M2.062 12.348a1 1 0 0 1 0-.696 10.75 10.75 0 0 1 19.876 0 "
    "1 1 0 0 1 0 .696 10.75 10.75 0 0 1-19.876 0\" />",
    "<circle cx=\"12\" cy=\"12\" r=\"3\" />", nullptr};
const char *const kFileInput[] = {
    "<path d=\"M14 2v5a1 1 0 0 0 1 1h5\" />",
    "<path d=\"M4 11V4a2 2 0 0 1 2-2h8a2.4 2.4 0 0 1 "
    "1.706.706l3.588 3.588A2.4 2.4 0 0 1 20 8v12a2 2 0 0 1-2 2H6a2 2 0 0 "
    "1-2-2v-1\" />",
    "<path d=\"M4 15h8\" />", "<path d=\"m9 18 3-3-3-3\" />", nullptr};
const char *const kFileOutput[] = {
    "<path d=\"M14 2v5a1 1 0 0 0 1 1h5\" />",
    "<path d=\"M4 9.344V4a2 2 0 0 1 2-2h8a2.4 2.4 0 0 1 "
    "1.706.706l3.588 3.588A2.4 2.4 0 0 1 20 8v12a2 2 0 0 1-2 2H6a2 2 0 0 "
    "1-1.821-1.172\" />",
    "<path d=\"m7 12-3 3\" />", "<path d=\"m7 18-3-3h8\" />", nullptr};
const char *const kLink[] = {
    "<path d=\"m11 6 1.5-1.5a5 5 0 0 1 8.415 3.51A5 5 0 0 1 19.5 11.5L18 "
    "13\" />",
    "<path d=\"m13 18-1.5 1.5a5 5 0 0 1-8.415-3.51A5 5 0 0 1 4.5 12.5L6 "
    "11\" />",
    "<path d=\"m9 15 6-6\" />", nullptr};
const char *const kPanelBottom[] = {
    "<rect width=\"18\" height=\"18\" x=\"3\" y=\"3\" rx=\"2\" />",
    "<path d=\"M3 15h18\" />", nullptr};
const char *const kShare2[] = {
    "<circle cx=\"18\" cy=\"5\" r=\"3\" />",
    "<circle cx=\"6\" cy=\"12\" r=\"3\" />",
    "<circle cx=\"18\" cy=\"19\" r=\"3\" />",
    "<line x1=\"8.59\" x2=\"15.42\" y1=\"13.51\" y2=\"17.49\" />",
    "<line x1=\"15.41\" x2=\"8.59\" y1=\"6.51\" y2=\"10.49\" />", nullptr};
const char *const kTag[] = {
    "<path d=\"M12.586 2.586A2 2 0 0 0 11.172 2H4a2 2 0 0 0-2 2v7.172a2 2 "
    "0 0 0 .586 1.414l8.704 8.704a2.426 2.426 0 0 0 3.42 0l6.58-6.58a2.426 "
    "2.426 0 0 0 0-3.42z\" />",
    "<circle cx=\"7.5\" cy=\"7.5\" r=\".5\" fill=\"currentColor\" />",
    nullptr};
// clang-format on

const LucideIcon kIcons[] = {
    {"arrow-left", kArrowLeft},
    {"arrow-up-down", kArrowUpDown},
    {"arrow-up-right", kArrowUpRight},
    {"bell", kBell},
    {"bookmark", kBookmark},
    {"bookmark-check", kBookmarkCheck},
    {"calendar", kCalendar},
    {"chart-spline", kChartSpline},
    {"check", kCheck},
    {"chevron-down", kChevronDown},
    {"chevron-left", kChevronLeft},
    {"chevron-right", kChevronRight},
    {"chevron-up", kChevronUp},
    {"chevrons-left", kChevronsLeft},
    {"circle", kCircle},
    {"circle-question-mark", kCircleQuestionMark},
    {"clock", kClock},
    {"cloud", kCloud},
    {"code", kCode},
    {"copy", kCopy},
    {"download", kDownload},
    {"ellipsis", kEllipsis},
    {"ellipsis-vertical", kEllipsisVertical},
    {"eraser", kEraser},
    {"external-link", kExternalLink},
    {"eye", kEye},
    {"file", kFile},
    {"file-input", kFileInput},
    {"file-output", kFileOutput},
    {"files", kFiles},
    {"folder", kFolder},
    {"hand", kHand},
    {"heading-1", kHeading1},
    {"heading-2", kHeading2},
    {"heading-3", kHeading3},
    {"minus", kMinus},
{"infinity", kInfinity},
{"list-ordered", kListOrdered},
    {"arrow-up", kArrowUp},
    {"arrow-down", kArrowDown},
    {"highlighter", kHighlighter},
    {"house", kHouse},
    {"image", kImage},
    {"lasso", kLasso},
    {"layers", kLayers},
    {"layout-grid", kLayoutGrid},
    {"library-big", kLibraryBig},
    {"link", kLink},
    {"list", kList},
    {"list-todo", kListTodo},
    {"menu", kMenu},
    {"message-circle", kMessageCircle},
    {"monitor-smartphone", kMonitorSmartphone},
    {"move-horizontal", kMoveHorizontal},
    {"network", kNetwork},
    {"notebook-pen", kNotebookPen},
    {"paintbrush", kPaintbrush},
    {"palette", kPalette},
    {"panel-bottom", kPanelBottom},
    {"panel-left", kPanelLeft},
    {"panel-right", kPanelRight},
    {"panel-top", kPanelTop},
    {"pen", kPen},
    {"pencil", kPencil},
    {"pi", kPi},
    {"picture-in-picture-2", kPictureInPicture2},
    {"plus", kPlus},
    {"quote", kQuote},
    {"redo-2", kRedo2},
    {"rotate-ccw-clock", kRotateCcwClock},
    {"rows-3", kRows3},
    {"ruler", kRuler},
    {"save", kSave},
    {"search", kSearch},
    {"settings", kSettings},
    {"shapes", kShapes},
    {"share-2", kShare2},
    {"sigma", kSigma},
    {"sliders-horizontal", kSlidersHorizontal},
    {"square", kSquare},
    {"square-dashed", kSquareDashed},
    {"square-pen", kSquarePen},
    {"star", kStar},
    {"sticky-note", kStickyNote},
    {"tag", kTag},
    {"trash", kTrash},
    {"triangle-right", kTriangleRight},
    {"type", kType},
    {"undo-2", kUndo2},
    {"upload", kUpload},
    {"user", kUser},
    {"wand-sparkles", kWandSparkles},
    {"waypoints", kWaypoints},
    {"x", kX},
    {"zoom-in", kZoomIn},
    {"zoom-out", kZoomOut},
    // custom
    {"line", kLine},
    {"axes", kAxes},
    {"sine", kSine},
};

// ------------------------------------------------------------- parsing ---

QString attr(const QString &el, const QString &name) {
  const QString key = name + QLatin1String("=\"");
  int i = 0;
  for (;;) {
    i = el.indexOf(key, i);
    if (i < 0)
      return QString();
    // Require a word boundary before the key: "x" must not match "rx".
    if (i == 0 || el[i - 1].isSpace())
      break;
    ++i;
  }
  const int j = el.indexOf(QLatin1Char('"'), i + key.size());
  return j < 0 ? QString() : el.mid(i + key.size(), j - i - key.size());
}

qreal num(const QString &el, const QString &name, qreal def = 0.0) {
  const QString v = attr(el, name);
  return v.isEmpty() ? def : v.toDouble();
}

// Split a path `d` string into commands + numbers.
struct PathParser {
  QString s;
  int pos = 0;

  QChar peekCmd() {
    while (pos < s.size() && (s[pos].isSpace() || s[pos] == QLatin1Char(',')))
      ++pos;
    if (pos < s.size() && s[pos].isLetter())
      return s[pos];
    return QChar();
  }
  QChar takeCmd() {
    const QChar c = peekCmd();
    if (!c.isNull())
      ++pos;
    return c;
  }
  bool hasNumber() {
    while (pos < s.size() && (s[pos].isSpace() || s[pos] == QLatin1Char(',')))
      ++pos;
    if (pos >= s.size())
      return false;
    const QChar c = s[pos];
    return c.isDigit() || c == QLatin1Char('-') || c == QLatin1Char('+') ||
           c == QLatin1Char('.');
  }
  qreal number() {
    while (pos < s.size() && (s[pos].isSpace() || s[pos] == QLatin1Char(',')))
      ++pos;
    const int start = pos;
    if (pos < s.size() && (s[pos] == QLatin1Char('-') || s[pos] == QLatin1Char('+')))
      ++pos;
    while (pos < s.size() && s[pos].isDigit())
      ++pos;
    if (pos < s.size() && s[pos] == QLatin1Char('.')) { // at most one '.'
      ++pos;
      while (pos < s.size() && s[pos].isDigit())
        ++pos;
    }
    if (pos < s.size() && (s[pos] == QLatin1Char('e') || s[pos] == QLatin1Char('E'))) {
      ++pos;
      if (pos < s.size() && (s[pos] == QLatin1Char('-') || s[pos] == QLatin1Char('+')))
        ++pos;
      while (pos < s.size() && s[pos].isDigit())
        ++pos;
    }
    return s.mid(start, pos - start).toDouble();
  }
};

// Endpoint-parametrized arc → cubic segments appended to `path`.
void arcTo(QPainterPath &path, qreal rx, qreal ry, qreal xRot, bool large,
           bool sweep, QPointF to) {
  const QPointF from = path.currentPosition();
  if (rx == 0.0 || ry == 0.0 || (from - to).manhattanLength() < 1e-6) {
    path.lineTo(to);
    return;
  }
  rx = std::fabs(rx);
  ry = std::fabs(ry);
  const qreal phi = qDegreesToRadians(xRot);
  const qreal cosPhi = std::cos(phi), sinPhi = std::sin(phi);
  const qreal dx = (from.x() - to.x()) / 2.0;
  const qreal dy = (from.y() - to.y()) / 2.0;
  const qreal x1p = cosPhi * dx + sinPhi * dy;
  const qreal y1p = -sinPhi * dx + cosPhi * dy;
  qreal lam = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry);
  if (lam > 1.0) {
    const qreal f = std::sqrt(lam);
    rx *= f;
    ry *= f;
  }
  qreal num = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p;
  qreal den = rx * rx * y1p * y1p + ry * ry * x1p * x1p;
  qreal co = den > 0 ? std::sqrt(qMax(0.0, num / den)) : 0.0;
  if (large == sweep)
    co = -co;
  const qreal cxp = co * rx * y1p / ry;
  const qreal cyp = -co * ry * x1p / rx;
  const qreal cx = cosPhi * cxp - sinPhi * cyp + (from.x() + to.x()) / 2.0;
  const qreal cy = sinPhi * cxp + cosPhi * cyp + (from.y() + to.y()) / 2.0;

  auto angle = [](qreal ux, qreal uy, qreal vx, qreal vy) {
    const qreal d = std::sqrt((ux * ux + uy * uy) * (vx * vx + vy * vy));
    qreal a = std::acos(qBound(-1.0, (ux * vx + uy * vy) / d, 1.0));
    if (ux * vy - uy * vx < 0)
      a = -a;
    return a;
  };
  qreal theta1 = angle(1, 0, (x1p - cxp) / rx, (y1p - cyp) / ry);
  qreal dTheta = angle((x1p - cxp) / rx, (y1p - cyp) / ry,
                       (-x1p - cxp) / rx, (-y1p - cyp) / ry);
  if (!sweep && dTheta > 0)
    dTheta -= 2.0 * M_PI;
  else if (sweep && dTheta < 0)
    dTheta += 2.0 * M_PI;

  const int segs = qMax(1, int(std::ceil(std::fabs(dTheta) / (M_PI / 2.0))));
  const qreal delta = dTheta / segs;
  for (int i = 0; i < segs; ++i) {
    const qreal t1 = theta1 + i * delta;
    const qreal t2 = t1 + delta;
    const qreal alpha =
        (4.0 / 3.0) * std::tan((t2 - t1) / 4.0);
    const qreal c1 = std::cos(t1), s1 = std::sin(t1);
    const qreal c2 = std::cos(t2), s2 = std::sin(t2);
    auto pt = [&](qreal ct, qreal st) {
      return QPointF(cx + rx * ct * cosPhi - ry * st * sinPhi,
                     cy + rx * ct * sinPhi + ry * st * cosPhi);
    };
    const QPointF p1 = pt(c1, s1);
    const QPointF p2 = pt(c2, s2);
    const QPointF d1(-rx * s1 * cosPhi - ry * c1 * sinPhi,
                     -rx * s1 * sinPhi + ry * c1 * cosPhi);
    const QPointF d2(-rx * s2 * cosPhi - ry * c2 * sinPhi,
                     -rx * s2 * sinPhi + ry * c2 * cosPhi);
    path.cubicTo(p1 + alpha * d1, p2 - alpha * d2, p2);
  }
}

void parsePathData(QPainterPath &path, const QString &d) {
  PathParser pp{d};
  QChar cmd;
  QPointF cur, start, prevC2, prevQ;
  bool haveC = false, haveQ = false;
  while (pp.pos < pp.s.size()) {
    QChar c = pp.peekCmd();
    if (!c.isNull())
      cmd = pp.takeCmd();
    else if (cmd == QLatin1Char('M'))
      cmd = QLatin1Char('L'); // implicit lineto after moveto
    else if (cmd == QLatin1Char('m'))
      cmd = QLatin1Char('l');
    const bool rel = cmd.isLower();
    const QChar up = cmd.toUpper();
    if (up != QLatin1Char('C') && up != QLatin1Char('S'))
      haveC = false;
    if (up != QLatin1Char('Q') && up != QLatin1Char('T'))
      haveQ = false;
    if (up == QLatin1Char('Z')) {
      if (pp.hasNumber())
        break; // malformed: coordinates after close
      path.closeSubpath();
      cur = start;
      continue;
    }
    if (up == QLatin1Char('M')) {
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF pt(x, y);
      if (rel)
        pt += cur;
      path.moveTo(pt);
      start = pt;
      cur = pt;
      continue;
    }
    if (!pp.hasNumber())
      break;
    if (up == QLatin1Char('L')) {
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF pt(x, y);
      if (rel)
        pt += cur;
      path.lineTo(pt);
      cur = pt;
    } else if (up == QLatin1Char('H')) {
      qreal x = pp.number();
      if (rel)
        x += cur.x();
      path.lineTo(x, cur.y());
      cur.setX(x);
    } else if (up == QLatin1Char('V')) {
      qreal y = pp.number();
      if (rel)
        y += cur.y();
      path.lineTo(cur.x(), y);
      cur.setY(y);
    } else if (up == QLatin1Char('C')) {
      const qreal c1x = pp.number();
      const qreal c1y = pp.number();
      const qreal c2x = pp.number();
      const qreal c2y = pp.number();
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF c1(c1x, c1y), c2(c2x, c2y), pt(x, y);
      if (rel) {
        c1 += cur;
        c2 += cur;
        pt += cur;
      }
      path.cubicTo(c1, c2, pt);
      prevC2 = c2;
      haveC = true;
      cur = pt;
    } else if (up == QLatin1Char('S')) {
      QPointF c1 = haveC ? 2.0 * cur - prevC2 : cur;
      const qreal c2x = pp.number();
      const qreal c2y = pp.number();
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF c2(c2x, c2y), pt(x, y);
      if (rel) {
        c2 += cur;
        pt += cur;
      }
      path.cubicTo(c1, c2, pt);
      prevC2 = c2;
      haveC = true;
      cur = pt;
    } else if (up == QLatin1Char('Q')) {
      const qreal c1x = pp.number();
      const qreal c1y = pp.number();
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF c1(c1x, c1y), pt(x, y);
      if (rel) {
        c1 += cur;
        pt += cur;
      }
      path.quadTo(c1, pt);
      prevQ = c1;
      haveQ = true;
      cur = pt;
    } else if (up == QLatin1Char('T')) {
      QPointF c1 = haveQ ? 2.0 * cur - prevQ : cur;
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF pt(x, y);
      if (rel)
        pt += cur;
      path.quadTo(c1, pt);
      prevQ = c1;
      haveQ = true;
      cur = pt;
    } else if (up == QLatin1Char('A')) {
      const qreal rx = pp.number();
      const qreal ry = pp.number();
      const qreal rot = pp.number();
      const int large = int(pp.number());
      const int sweep = int(pp.number());
      const qreal x = pp.number();
      const qreal y = pp.number();
      QPointF pt(x, y);
      if (rel)
        pt += cur;
      arcTo(path, rx, ry, rot, large != 0, sweep != 0, pt);
      cur = pt;
    } else {
      break;
    }
  }
}

QVector<QPointF> parsePoints(const QString &pts) {
  QVector<QPointF> out;
  const auto parts = pts.simplified().split(QLatin1Char(' '));
  for (const auto &pair : parts) {
    const auto xy = pair.split(QLatin1Char(','));
    if (xy.size() == 2)
      out.append(QPointF(xy[0].toDouble(), xy[1].toDouble()));
  }
  return out;
}

void addElement(QPainterPath &path, QPainterPath &fillPath,
                const QString &el) {
  // Elements with their own fill (e.g. fill="currentColor" dots in the
  // palette icon) are filled AND stroked like every element, so the shape
  // goes into both paths.
  const QString fillAttr = attr(el, QStringLiteral("fill"));
  const bool filled =
      !fillAttr.isEmpty() && fillAttr != QLatin1String("none");
  QPainterPath shape;
  if (el.startsWith(QLatin1String("<path"))) {
    parsePathData(shape, attr(el, QStringLiteral("d")));
  } else if (el.startsWith(QLatin1String("<circle"))) {
    const qreal r = num(el, QStringLiteral("r"));
    shape.addEllipse(QPointF(num(el, QStringLiteral("cx")),
                             num(el, QStringLiteral("cy"))),
                     r, r);
  } else if (el.startsWith(QLatin1String("<ellipse"))) {
    shape.addEllipse(QPointF(num(el, QStringLiteral("cx")),
                             num(el, QStringLiteral("cy"))),
                     num(el, QStringLiteral("rx")),
                     num(el, QStringLiteral("ry")));
  } else if (el.startsWith(QLatin1String("<rect"))) {
    const qreal x = num(el, QStringLiteral("x"));
    const qreal y = num(el, QStringLiteral("y"));
    const qreal w = num(el, QStringLiteral("width"));
    const qreal h = num(el, QStringLiteral("height"));
    qreal rx = num(el, QStringLiteral("rx"), -1);
    qreal ry = num(el, QStringLiteral("ry"), -1);
    if (rx < 0)
      rx = ry < 0 ? 0 : ry; // per spec: missing rx/ry defaults to the other
    if (ry < 0)
      ry = rx;
    if (rx > 0 || ry > 0)
      shape.addRoundedRect(x, y, w, h, rx, ry);
    else
      shape.addRect(x, y, w, h);
  } else if (el.startsWith(QLatin1String("<line"))) {
    shape.moveTo(num(el, QStringLiteral("x1")), num(el, QStringLiteral("y1")));
    shape.lineTo(num(el, QStringLiteral("x2")), num(el, QStringLiteral("y2")));
  } else if (el.startsWith(QLatin1String("<polyline")) ||
             el.startsWith(QLatin1String("<polygon"))) {
    const auto pts = parsePoints(attr(el, QStringLiteral("points")));
    if (pts.isEmpty())
      return;
    shape.moveTo(pts[0]);
    for (int i = 1; i < pts.size(); ++i)
      shape.lineTo(pts[i]);
    if (el.startsWith(QLatin1String("<polygon")))
      shape.closeSubpath();
  }
  path.addPath(shape);
  if (filled)
    fillPath.addPath(shape);
}

const QHash<QString, QString> &lucideMap() {
  static const QHash<QString, QString> map = {
      {QStringLiteral("pen"), QStringLiteral("pen")},
      {QStringLiteral("pencil"), QStringLiteral("pencil")},
      {QStringLiteral("highlighter"), QStringLiteral("highlighter")},
      {QStringLiteral("eraser"), QStringLiteral("eraser")},
      {QStringLiteral("select"), QStringLiteral("lasso")},
      {QStringLiteral("lasso"), QStringLiteral("lasso")},
      {QStringLiteral("lasso_loop"), QStringLiteral("lasso")},
      {QStringLiteral("select_rect"), QStringLiteral("square-dashed")},
      {QStringLiteral("ruler"), QStringLiteral("ruler")},
      {QStringLiteral("measure"), QStringLiteral("ruler")},
      {QStringLiteral("shape"), QStringLiteral("shapes")},
      {QStringLiteral("rect"), QStringLiteral("square")},
      {QStringLiteral("ellipse"), QStringLiteral("circle")},
      {QStringLiteral("circle"), QStringLiteral("circle")},
      {QStringLiteral("arrow"), QStringLiteral("arrow-up-right")},
      {QStringLiteral("laser"), QStringLiteral("wand-sparkles")},
      {QStringLiteral("graph"), QStringLiteral("chart-spline")},
      {QStringLiteral("coordinategraph"), QStringLiteral("chart-spline")},
      {QStringLiteral("stickynote"), QStringLiteral("sticky-note")},
 {QStringLiteral("sticky-note"), QStringLiteral("sticky-note")},
      {QStringLiteral("note"), QStringLiteral("sticky-note")},
      {QStringLiteral("note_bnote"), QStringLiteral("sticky-note")},
      {QStringLiteral("bnote"), QStringLiteral("sticky-note")},
      {QStringLiteral("text"), QStringLiteral("type")},
      {QStringLiteral("image"), QStringLiteral("image")},
      {QStringLiteral("hand"), QStringLiteral("hand")},
      {QStringLiteral("undo"), QStringLiteral("undo-2")},
      {QStringLiteral("redo"), QStringLiteral("redo-2")},
      {QStringLiteral("settings"), QStringLiteral("sliders-horizontal")},
      {QStringLiteral("more"), QStringLiteral("ellipsis")},
      {QStringLiteral("more_pill"), QStringLiteral("ellipsis-vertical")},
      {QStringLiteral("ellipsis"), QStringLiteral("ellipsis")},
      {QStringLiteral("gear"), QStringLiteral("settings")},
      {QStringLiteral("sliders_horizontal"), QStringLiteral("sliders-horizontal")},
      {QStringLiteral("add"), QStringLiteral("plus")},
      {QStringLiteral("plus"), QStringLiteral("plus")},
      {QStringLiteral("zoom_in"), QStringLiteral("zoom-in")},
      {QStringLiteral("zoom_out"), QStringLiteral("zoom-out")},
      {QStringLiteral("fit_width"), QStringLiteral("move-horizontal")},
      {QStringLiteral("fit_page"), QStringLiteral("file")},
      {QStringLiteral("formula"), QStringLiteral("sigma")},
      {QStringLiteral("pi"), QStringLiteral("pi")},
      {QStringLiteral("set_square"), QStringLiteral("triangle-right")},
      {QStringLiteral("geodreieck"), QStringLiteral("triangle-right")},
      // App chrome (library rail, dashboard, note chrome, dialogs).
      {QStringLiteral("home"), QStringLiteral("house")},
      {QStringLiteral("folder"), QStringLiteral("folder")},
      {QStringLiteral("star"), QStringLiteral("star")},
      {QStringLiteral("search"), QStringLiteral("search")},
      {QStringLiteral("bell"), QStringLiteral("bell")},
      {QStringLiteral("person"), QStringLiteral("user")},
      {QStringLiteral("help"), QStringLiteral("circle-question-mark")},
      {QStringLiteral("trash"), QStringLiteral("trash")},
      {QStringLiteral("delete"), QStringLiteral("trash")},
      {QStringLiteral("history"), QStringLiteral("rotate-ccw-clock")},
      {QStringLiteral("sidebar_panel"), QStringLiteral("panel-left")},
      {QStringLiteral("inspector_panel"), QStringLiteral("panel-right")},
      {QStringLiteral("grid_tiles"), QStringLiteral("layout-grid")},
      {QStringLiteral("overview"), QStringLiteral("layout-grid")},
      {QStringLiteral("list_lines"), QStringLiteral("list")},
      {QStringLiteral("network"), QStringLiteral("network")},
      {QStringLiteral("graph_links"), QStringLiteral("waypoints")},
      {QStringLiteral("layers"), QStringLiteral("layers")},
      {QStringLiteral("calendar"), QStringLiteral("calendar")},
      {QStringLiteral("chat"), QStringLiteral("message-circle")},
      {QStringLiteral("apps"), QStringLiteral("layout-grid")},
      {QStringLiteral("grid_menu"), QStringLiteral("layout-grid")},
      {QStringLiteral("compose"), QStringLiteral("square-pen")},
      {QStringLiteral("edit_note"), QStringLiteral("notebook-pen")},
      {QStringLiteral("bookmark"), QStringLiteral("bookmark")},
      {QStringLiteral("bookmarks"), QStringLiteral("bookmark-check")},
      {QStringLiteral("clock"), QStringLiteral("clock")},
      {QStringLiteral("library"), QStringLiteral("library-big")},
      {QStringLiteral("chevron_left"), QStringLiteral("chevron-left")},
      {QStringLiteral("chevron_right"), QStringLiteral("chevron-right")},
      {QStringLiteral("chevron_up"), QStringLiteral("chevron-up")},
      {QStringLiteral("chevron_down"), QStringLiteral("chevron-down")},
      {QStringLiteral("chevron_rail"), QStringLiteral("chevrons-left")},
      {QStringLiteral("layout_rows"), QStringLiteral("rows-3")},
      {QStringLiteral("layout_single"), QStringLiteral("square")},
      {QStringLiteral("save"), QStringLiteral("save")},
      {QStringLiteral("palette"), QStringLiteral("palette")},
      {QStringLiteral("brush_size"), QStringLiteral("paintbrush")},
      {QStringLiteral("dock_float"), QStringLiteral("picture-in-picture-2")},
      {QStringLiteral("dock_fixed"), QStringLiteral("panel-top")},
      {QStringLiteral("close"), QStringLiteral("x")},
      {QStringLiteral("cloud"), QStringLiteral("cloud")},
      {QStringLiteral("device"), QStringLiteral("monitor-smartphone")},
      {QStringLiteral("menu"), QStringLiteral("menu")},
      {QStringLiteral("menu_pill"), QStringLiteral("menu")},
      {QStringLiteral("pages"), QStringLiteral("files")},
      {QStringLiteral("pages_pill"), QStringLiteral("files")},
      {QStringLiteral("settings_pill"), QStringLiteral("settings")},
      {QStringLiteral("arrow_left"), QStringLiteral("arrow-left")},
      // menu / overlay chrome
      {QStringLiteral("copy"), QStringLiteral("copy")},
      {QStringLiteral("tag"), QStringLiteral("tag")},
      {QStringLiteral("share"), QStringLiteral("share-2")},
      {QStringLiteral("link"), QStringLiteral("link")},
      {QStringLiteral("download"), QStringLiteral("download")},
      {QStringLiteral("export"), QStringLiteral("download")},
      {QStringLiteral("upload"), QStringLiteral("upload")},
      {QStringLiteral("import"), QStringLiteral("upload")},
      {QStringLiteral("file_input"), QStringLiteral("file-input")},
      {QStringLiteral("file_output"), QStringLiteral("file-output")},
      {QStringLiteral("sort"), QStringLiteral("arrow-up-down")},
      {QStringLiteral("arrow_up_down"), QStringLiteral("arrow-up-down")},
      {QStringLiteral("panel_bottom"), QStringLiteral("panel-bottom")},
      {QStringLiteral("dock_bottom"), QStringLiteral("panel-bottom")},
      {QStringLiteral("check"), QStringLiteral("check")},
      {QStringLiteral("heading_1"), QStringLiteral("heading-1")},
      {QStringLiteral("heading_2"), QStringLiteral("heading-2")},
      {QStringLiteral("heading_3"), QStringLiteral("heading-3")},
      {QStringLiteral("divider"), QStringLiteral("minus")},
      {QStringLiteral("arrow_up"), QStringLiteral("arrow-up")},
      {QStringLiteral("arrow_down"), QStringLiteral("arrow-down")},
      {QStringLiteral("todo"), QStringLiteral("list-todo")},
      {QStringLiteral("quote"), QStringLiteral("quote")},
      {QStringLiteral("code"), QStringLiteral("code")},
      {QStringLiteral("open"), QStringLiteral("external-link")},
      {QStringLiteral("external_link"), QStringLiteral("external-link")},
      {QStringLiteral("eye"), QStringLiteral("eye")},
      // kanonische Lucide-Namen duerfen auch direkt genutzt werden
      {QStringLiteral("file"), QStringLiteral("file")},
      {QStringLiteral("rows-3"), QStringLiteral("rows-3")},
      {QStringLiteral("infinity"), QStringLiteral("infinity")},
      {QStringLiteral("num_list"), QStringLiteral("list-ordered")},
      {QStringLiteral("list-ordered"), QStringLiteral("list-ordered")},
      // custom
      {QStringLiteral("line"), QStringLiteral("line")},
      {QStringLiteral("axes"), QStringLiteral("axes")},
      {QStringLiteral("axes2d"), QStringLiteral("axes")},
      {QStringLiteral("sine"), QStringLiteral("sine")},
      {QStringLiteral("sinegraph"), QStringLiteral("sine")},
  };
  return map;
}

QString lucideName(const QString &name) { return lucideMap().value(name); }

struct IconPaths {
  QPainterPath stroke;
  QPainterPath fill; // elements carrying their own fill (e.g. currentColor)
};

IconPaths iconPaths(const QString &name, bool *ok) {
  static QHash<QString, IconPaths> cache;
  if (auto it = cache.constFind(name); it != cache.constEnd()) {
    *ok = true;
    return it.value();
  }
  const QString ln = lucideName(name);
  if (ln.isEmpty()) {
    *ok = false;
    return {};
  }
  const LucideIcon *icon = nullptr;
  for (const auto &i : kIcons)
    if (ln == QLatin1String(i.name)) {
      icon = &i;
      break;
    }
  if (!icon) {
    *ok = false;
    return {};
  }
  IconPaths paths;
  for (const char *const *e = icon->elements; *e; ++e)
    addElement(paths.stroke, paths.fill, QString::fromLatin1(*e));
  cache.insert(name, paths);
  *ok = true;
  return paths;
}

} // namespace

QStringList blopLucideGlyphNames() {
  static const QHash<QString, QString> map = lucideMap();
  return map.keys();
}

QString blopLucideSvgMarkup(const QString &name) {
  const QString ln = lucideName(name);
  if (ln.isEmpty())
    return QString();
  for (const auto &i : kIcons)
    if (ln == QLatin1String(i.name)) {
      QString out;
      for (const char *const *e = i.elements; *e; ++e) {
        out += QString::fromLatin1(*e);
        out += QLatin1Char('\n');
      }
      return out;
    }
  return QString();
}

bool blopDrawLucideGlyph64(QPainter *p, const QString &name,
                           const QColor &ink) {
  bool ok = false;
  const IconPaths paths = iconPaths(name, &ok);
  if (!ok || (paths.stroke.isEmpty() && paths.fill.isEmpty()))
    return false;
  p->save();
  p->scale(64.0 / 24.0, 64.0 / 24.0);
  p->setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p->setBrush(Qt::NoBrush);
  p->drawPath(paths.stroke);
  if (!paths.fill.isEmpty()) {
    p->setPen(Qt::NoPen);
    p->setBrush(ink);
    p->drawPath(paths.fill);
  }
  p->restore();
  return true;
}
