/*
 * Chiyuki button glyphs.
 *
 * Ported from the Chiyuki Maui CSD theme (close/maximize/restore/minimize
 * SVGs) and extended in the same style to every other KWin button type.
 *
 * All glyphs live on a 24x24 grid (same as the SVG viewBox) and are meant to
 * be stroked with a 2.4 wide pen with round caps and joins.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <KDecoration3/DecorationButton>

#include <QPainter>
#include <QPainterPath>

namespace Material
{
namespace ChiyukiIcons
{

constexpr qreal GridSize = 24.0;
constexpr qreal StrokeWidth = 2.4;

// close.svg: M6 6L18 18M18 6L6 18
inline void paintClose(QPainter *painter)
{
    painter->drawLine(QPointF(6, 6), QPointF(18, 18));
    painter->drawLine(QPointF(18, 6), QPointF(6, 18));
}

// maximize.svg: rect 6,6 12x12 rx 2.2
inline void paintMaximize(QPainter *painter)
{
    painter->drawRoundedRect(QRectF(6, 6, 12, 12), 2.2, 2.2);
}

// restore.svg: rect 5,9 10x10 rx 2 + back window outline
inline void paintRestore(QPainter *painter)
{
    painter->drawRoundedRect(QRectF(5, 9, 10, 10), 2, 2);

    QPainterPath back;
    back.moveTo(9, 9);
    back.lineTo(9, 7);
    back.arcTo(QRectF(9, 5, 4, 4), 180, -90);
    back.lineTo(17, 5);
    back.arcTo(QRectF(15, 5, 4, 4), 90, -90);
    back.lineTo(19, 13);
    back.arcTo(QRectF(15, 11, 4, 4), 0, -90);
    back.lineTo(15, 15);
    painter->drawPath(back);
}

// minimize.svg: M6 17H18
inline void paintMinimize(QPainter *painter)
{
    painter->drawLine(QPointF(6, 17), QPointF(18, 17));
}

// Bar on top, arrow pointing up (from the Chiyuki Aurorae keepabove.svg).
inline void paintKeepAbove(QPainter *painter)
{
    painter->drawLine(QPointF(6, 6), QPointF(18, 6));
    painter->drawLine(QPointF(12, 19.2), QPointF(12, 10.8));
    QPainterPath arrow;
    arrow.moveTo(7.8, 15);
    arrow.lineTo(12, 10.8);
    arrow.lineTo(16.2, 15);
    painter->drawPath(arrow);
}

// Mirror image of keep above: bar at the bottom, arrow pointing down.
inline void paintKeepBelow(QPainter *painter)
{
    painter->drawLine(QPointF(6, 18), QPointF(18, 18));
    painter->drawLine(QPointF(12, 4.8), QPointF(12, 13.2));
    QPainterPath arrow;
    arrow.moveTo(7.8, 9);
    arrow.lineTo(12, 13.2);
    arrow.lineTo(16.2, 9);
    painter->drawPath(arrow);
}

// Ring with a dot (from the Chiyuki Aurorae alldesktops.svg).
// When pinned the dot grows to make the state readable.
inline void paintOnAllDesktops(QPainter *painter, bool checked)
{
    painter->drawEllipse(QPointF(12, 12), 6, 6);
    const QColor color = painter->pen().color();
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    const qreal r = checked ? 3.4 : 2.16;
    painter->drawEllipse(QPointF(12, 12), r, r);
    painter->restore();
}

// Bar on top with a chevron: up to roll the window up, down to unroll it.
inline void paintShade(QPainter *painter, bool shaded)
{
    painter->drawLine(QPointF(6, 6), QPointF(18, 6));
    QPainterPath chevron;
    if (shaded) {
        chevron.moveTo(7.5, 11.5);
        chevron.lineTo(12, 16);
        chevron.lineTo(16.5, 11.5);
    } else {
        chevron.moveTo(7.5, 16);
        chevron.lineTo(12, 11.5);
        chevron.lineTo(16.5, 16);
    }
    painter->drawPath(chevron);
}

// Question mark.
inline void paintContextHelp(QPainter *painter)
{
    QPainterPath hook;
    const QRectF circle(8.5, 5, 7, 7);
    hook.arcMoveTo(circle, 165);
    hook.arcTo(circle, 165, -245);
    hook.quadTo(QPointF(12, 12.6), QPointF(12, 14.2));
    painter->drawPath(hook);

    const QColor color = painter->pen().color();
    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawEllipse(QPointF(12, 18.4), 1.4, 1.4);
    painter->restore();
}

// Hamburger, same weight and length as minimize.
inline void paintApplicationMenu(QPainter *painter)
{
    painter->drawLine(QPointF(6, 7), QPointF(18, 7));
    painter->drawLine(QPointF(6, 12), QPointF(18, 12));
    painter->drawLine(QPointF(6, 17), QPointF(18, 17));
}

// Screen with stand; struck through while hidden from screen capture.
inline void paintExcludeFromCapture(QPainter *painter, bool checked)
{
    painter->drawRoundedRect(QRectF(5, 6, 14, 10), 2.2, 2.2);
    painter->drawLine(QPointF(9, 19), QPointF(15, 19));
    if (checked) {
        painter->drawLine(QPointF(4, 4), QPointF(20, 20));
    }
}

// Paints the glyph for the given button type. The painter must already be
// mapped so that the 24x24 grid covers the icon area.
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
        paintOnAllDesktops(painter, checked);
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

} // namespace ChiyukiIcons
} // namespace Material
