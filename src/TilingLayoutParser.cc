// SPDX-License-Identifier: GPL-2.0-or-later
#include "TilingLayoutParser.h"

#include <QRegularExpression>
#include <QStringList>

namespace Material
{

QString defaultTilingLayouts()
{
    return QStringLiteral("2x1\n1x2\nSPECIAL_KWIN_CUSTOM\n2x2");
}

QString tilingLayoutsForEditing(const QString &text)
{
    QStringList lines;
    for (const auto &line : text.split(QRegularExpression(QStringLiteral("[\\n;]")))) {
        const auto trimmed = line.trimmed();
        if (!trimmed.isEmpty()) lines.append(trimmed);
    }
    return lines.join(QLatin1Char('\n'));
}

static bool parseZone(const QString &token, QVector<QRectF> &zones)
{
    static const QRegularExpression grid(QStringLiteral("^(\\d+)\\s*[xX]\\s*(\\d+)$"));
    const auto gridMatch = grid.match(token);
    if (gridMatch.hasMatch()) {
        const int columns = gridMatch.captured(1).toInt();
        const int rows = gridMatch.captured(2).toInt();
        if (columns < 1 || rows < 1 || columns > 12 || rows > 12) return false;
        for (int row = 0; row < rows; ++row) {
            for (int column = 0; column < columns; ++column) {
                zones.append(QRectF(qreal(column) / columns, qreal(row) / rows, 1.0 / columns, 1.0 / rows));
            }
        }
        return true;
    }

    const auto parts = token.split(QLatin1Char(','));
    if (parts.size() != 4) return false;
    qreal values[4];
    for (int i = 0; i < 4; ++i) {
        bool ok = false;
        values[i] = parts[i].trimmed().toDouble(&ok);
        if (!ok) return false;
    }
    const QRectF rect = QRectF(values[0] / 100.0, values[1] / 100.0, values[2] / 100.0, values[3] / 100.0)
                            .intersected(QRectF(0, 0, 1, 1));
    if (rect.width() <= 0.001 || rect.height() <= 0.001) return false;
    zones.append(rect);
    return true;
}

QVector<ParsedTilingLayout> parseTilingLayouts(const QString &text)
{
    QVector<ParsedTilingLayout> result;
    for (const auto &rawLine : text.split(QRegularExpression(QStringLiteral("[\\n;]")))) {
        const auto line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) continue;
        if (line == QLatin1String("SPECIAL_KWIN_CUSTOM")) {
            ParsedTilingLayout custom;
            custom.kwinCustom = true;
            result.append(custom);
            continue;
        }
        ParsedTilingLayout layout;
        bool valid = true;
        for (const auto &token : line.split(QLatin1Char('+'))) {
            if (!parseZone(token.trimmed(), layout.zones)) {
                valid = false;
                break;
            }
        }
        if (valid && !layout.zones.isEmpty()) result.append(layout);
    }
    return result;
}

Qt::Edges quickTileEdges(const QRectF &zone)
{
    const auto near = [](qreal a, qreal b) { return qAbs(a - b) < 0.005; };
    const auto is = [&](qreal x, qreal y, qreal w, qreal h) {
        return near(zone.x(), x) && near(zone.y(), y) && near(zone.width(), w) && near(zone.height(), h);
    };
    if (is(0, 0, .5, 1)) return Qt::LeftEdge;
    if (is(.5, 0, .5, 1)) return Qt::RightEdge;
    if (is(0, 0, 1, .5)) return Qt::TopEdge;
    if (is(0, .5, 1, .5)) return Qt::BottomEdge;
    if (is(0, 0, .5, .5)) return Qt::TopEdge | Qt::LeftEdge;
    if (is(.5, 0, .5, .5)) return Qt::TopEdge | Qt::RightEdge;
    if (is(0, .5, .5, .5)) return Qt::BottomEdge | Qt::LeftEdge;
    if (is(.5, .5, .5, .5)) return Qt::BottomEdge | Qt::RightEdge;
    return {};
}

}
