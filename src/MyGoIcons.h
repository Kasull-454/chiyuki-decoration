/*
 * MyGo window-control glyphs.
 *
 * Close, maximize, restore, minimize and keep-above follow the Chiyuki
 * window-controls spec (first implemented in SiC-tty/MyGo): a 16x16 viewBox
 * stroked at 1.35 with round caps and joins. The other KWin buttons are
 * drawn in the same language.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <KDecoration3/DecorationButton>

#include <QPainter>
#include <QPainterPath>

namespace Material
{
namespace MyGoIcons
{

constexpr qreal GridSize = 16.0;
constexpr qreal StrokeWidth = 1.35;

inline void fillDot(QPainter *painter, const QPointF &center, qreal radius)
{
    const QColor color = painter->pen().color();
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawEllipse(center, radius, radius);
    painter->restore();
}

// <path d="M4.2 4.2l7.6 7.6M11.8 4.2l-7.6 7.6"/>
inline void paintClose(QPainter *painter)
{
    painter->drawLine(QPointF(4.2, 4.2), QPointF(11.8, 11.8));
    painter->drawLine(QPointF(11.8, 4.2), QPointF(4.2, 11.8));
}

// <rect x="3.5" y="3.5" width="9" height="9" rx="1.5"/>
inline void paintMaximize(QPainter *painter)
{
    painter->drawRoundedRect(QRectF(3.5, 3.5, 9, 9), 1.5, 1.5);
}

// <rect x="3.5" y="5.5" width="7" height="7" rx="1.2"/>
// <path d="M5.5 3.5h5.5a1.5 1.5 0 0 1 1.5 1.5v5.5"/>
inline void paintRestore(QPainter *painter)
{
    painter->drawRoundedRect(QRectF(3.5, 5.5, 7, 7), 1.2, 1.2);
    QPainterPath back;
    back.moveTo(5.5, 3.5);
    back.lineTo(11, 3.5);
    back.arcTo(QRectF(9.5, 3.5, 3, 3), 90, -90);
    back.lineTo(12.5, 10.5);
    painter->drawPath(back);
}

// <path d="M3.5 8h9"/>
inline void paintMinimize(QPainter *painter)
{
    painter->drawLine(QPointF(3.5, 8), QPointF(12.5, 8));
}

// Provisional spec glyph: circle r 5.6 with a filled dot r 1.3.
inline void paintKeepAbove(QPainter *painter)
{
    painter->drawEllipse(QPointF(8, 8), 5.6, 5.6);
    fillDot(painter, QPointF(8, 8), 1.3);
}

// Keep below: the keep-above ring dropped onto a floor line.
inline void paintKeepBelow(QPainter *painter)
{
    painter->drawEllipse(QPointF(8, 6.6), 3.6, 3.6);
    fillDot(painter, QPointF(8, 6.6), 1.0);
    painter->drawLine(QPointF(3.5, 12.5), QPointF(12.5, 12.5));
}

// On all desktops: a 2x2 grid of desktops.
inline void paintOnAllDesktops(QPainter *painter)
{
    for (const qreal x : {3.5, 9.0}) {
        for (const qreal y : {3.5, 9.0}) {
            painter->drawRoundedRect(QRectF(x, y, 3.5, 3.5), 0.9, 0.9);
        }
    }
}

// Shade: a lid with a chevron, up to roll up and down to unroll.
inline void paintShade(QPainter *painter, bool shaded)
{
    painter->drawLine(QPointF(3.5, 4), QPointF(12.5, 4));
    QPainterPath chevron;
    if (shaded) {
        chevron.moveTo(5, 8);
        chevron.lineTo(8, 11);
        chevron.lineTo(11, 8);
    } else {
        chevron.moveTo(5, 11);
        chevron.lineTo(8, 8);
        chevron.lineTo(11, 11);
    }
    painter->drawPath(chevron);
}

inline void paintContextHelp(QPainter *painter)
{
    QPainterPath hook;
    const QRectF circle(5.6, 2.8, 4.8, 4.8);
    hook.arcMoveTo(circle, 165);
    hook.arcTo(circle, 165, -245);
    hook.quadTo(QPointF(8, 8), QPointF(8, 9.4));
    painter->drawPath(hook);
    fillDot(painter, QPointF(8, 12.4), 0.95);
}

// Three lines with the same length as minimize.
inline void paintApplicationMenu(QPainter *painter)
{
    for (const qreal y : {4.5, 8.0, 11.5}) {
        painter->drawLine(QPointF(3.5, y), QPointF(12.5, y));
    }
}

inline void paintExcludeFromCapture(QPainter *painter, bool checked)
{
    painter->drawRoundedRect(QRectF(2.5, 3.5, 11, 7.5), 1.5, 1.5);
    painter->drawLine(QPointF(6, 13.2), QPointF(10, 13.2));
    if (checked) {
        painter->drawLine(QPointF(2.5, 2.5), QPointF(13.5, 13.5));
    }
}

// Paints the glyph for the given button type on the 16x16 grid.
inline bool paint(KDecoration3::DecorationButtonType type, QPainter *painter, bool checked)
{
    switch (type) {
    case KDecoration3::DecorationButtonType::Close:
        paintClose(painter);
        return true;
    case KDecoration3::DecorationButtonType::Maximize:
        checked ? paintRestore(painter) : paintMaximize(painter);
        return true;
    case KDecoration3::DecorationButtonType::Minimize:
        paintMinimize(painter);
        return true;
    case KDecoration3::DecorationButtonType::KeepAbove:
        paintKeepAbove(painter);
        return true;
    case KDecoration3::DecorationButtonType::KeepBelow:
        paintKeepBelow(painter);
        return true;
    case KDecoration3::DecorationButtonType::OnAllDesktops:
        paintOnAllDesktops(painter);
        return true;
    case KDecoration3::DecorationButtonType::Shade:
        paintShade(painter, checked);
        return true;
    case KDecoration3::DecorationButtonType::ContextHelp:
        paintContextHelp(painter);
        return true;
    case KDecoration3::DecorationButtonType::ApplicationMenu:
        paintApplicationMenu(painter);
        return true;
#if HAVE_EXCLUDE_FROM_CAPTURE
    case KDecoration3::DecorationButtonType::ExcludeFromCapture:
        paintExcludeFromCapture(painter, checked);
        return true;
#endif
    default:
        return false;
    }
}

} // namespace MyGoIcons
} // namespace Material
