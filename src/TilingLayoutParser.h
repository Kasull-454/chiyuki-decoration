// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QRectF>
#include <QString>
#include <QVector>

namespace Material
{

// One preview in the tiling popup.
//
// The text format follows MouseTiler's popup layouts so they can be copied
// over: one layout per line, zones separated by "+", each zone either
// "x,y,width,height" in percent of the work area or a "CxR" grid shorthand
// (e.g. "2x1" = two columns, one row). Lines may also be separated by ";".
// "SPECIAL_KWIN_CUSTOM" places KWin's own custom tiling layout (Meta+T).
// Lines starting with "#" and unsupported MouseTiler specials are ignored.
struct ParsedTilingLayout {
    bool kwinCustom = false;
    QVector<QRectF> zones; // normalized to 0..1
};

QString defaultTilingLayouts();
QVector<ParsedTilingLayout> parseTilingLayouts(const QString &text);

// Turns ";" separators into one layout per line, for editing.
QString tilingLayoutsForEditing(const QString &text);

// Native KWin quick tile matching the zone, or no edges for a free zone.
Qt::Edges quickTileEdges(const QRectF &zone);

}
