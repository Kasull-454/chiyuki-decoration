// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "../TilingLayoutParser.h"

#include <KLocalizedString>

#include <QPainter>
#include <QPainterPath>
#include <QWidget>

namespace Material
{

// Live preview of the tiling popup layouts, drawn like the popup itself.
class TilingLayoutPreview : public QWidget
{
public:
    explicit TilingLayoutPreview(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    }

    void setLayouts(const QString &text, int columns)
    {
        m_layouts = parseTilingLayouts(text);
        m_columns = qMax(1, columns);
        updateGeometry();
        update();
    }

    int layoutCount() const { return int(m_layouts.size()); }

    QSize sizeHint() const override
    {
        const auto cell = cellSize();
        const int rows = m_layouts.isEmpty() ? 1 : int((m_layouts.size() + m_columns - 1) / m_columns);
        const int columns = qMin<int>(m_columns, qMax<int>(1, int(m_layouts.size())));
        return QSize(columns * cell.width() + (columns + 1) * gap(), rows * cell.height() + (rows + 1) * gap());
    }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto cell = cellSize();
        const int g = gap();
        const qreal radius = 6;

        QColor frame = palette().color(QPalette::Text);
        frame.setAlphaF(0.08);
        QColor zoneColor = palette().color(QPalette::Highlight);
        zoneColor.setAlphaF(0.55);
        QColor zoneBorder = palette().color(QPalette::Highlight);

        if (m_layouts.isEmpty()) {
            painter.setPen(palette().color(QPalette::PlaceholderText));
            painter.drawText(rect(), Qt::AlignCenter, i18nd("materialdecoration", "No valid layout: the default ones will be used"));
            return;
        }

        for (qsizetype i = 0; i < m_layouts.size(); ++i) {
            const int row = int(i / m_columns);
            const int column = int(i % m_columns);
            const QRectF box(g + column * (cell.width() + g), g + row * (cell.height() + g), cell.width(), cell.height());
            painter.setPen(Qt::NoPen);
            painter.setBrush(frame);
            painter.drawRoundedRect(box, radius, radius);

            const auto &layout = m_layouts[i];
            if (layout.kwinCustom) {
                painter.setPen(palette().color(QPalette::PlaceholderText));
                painter.drawText(box, Qt::AlignCenter | Qt::TextWordWrap, i18nd("materialdecoration", "KWin custom layout\n(Meta+T)"));
                continue;
            }
            const qreal inset = 3;
            for (const auto &zone : layout.zones) {
                QRectF r(box.x() + zone.x() * box.width(), box.y() + zone.y() * box.height(),
                         zone.width() * box.width(), zone.height() * box.height());
                r.adjust(inset, inset, -inset, -inset);
                if (r.width() <= 0 || r.height() <= 0) continue;
                painter.setPen(QPen(zoneBorder, 1));
                painter.setBrush(zoneColor);
                painter.drawRoundedRect(r, radius - 2, radius - 2);
            }
        }
    }

private:
    QSize cellSize() const
    {
        const int unit = fontMetrics().height();
        return QSize(unit * 6, unit * 4);
    }
    int gap() const { return qMax(4, fontMetrics().height() / 3); }

    QVector<ParsedTilingLayout> m_layouts;
    int m_columns = 2;
};

}
