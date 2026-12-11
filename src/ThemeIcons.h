/*
 * Window button icons from the system icon theme, as Klassy's
 * "System icon theme" style: window-close(-symbolic), window-maximize, ...
 * Used instead of the MyGo glyphs when the user picks them; a button whose
 * icon the theme lacks keeps its MyGo glyph.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <KDecoration3/DecorationButton>
#include <KIconLoader>

#include <QImage>
#include <QPainter>
#include <QPalette>
#include <QPixmap>

namespace Material
{
namespace ThemeIcons
{

// The symbolic icon if the theme has it, otherwise the full-colour one.
inline QString available(const QString &name)
{
    auto *loader = KIconLoader::global();
    const QString symbolic = name + QStringLiteral("-symbolic");
    if (loader->hasIcon(symbolic)) return symbolic;
    if (loader->hasIcon(name)) return name;
    return {};
}

inline QString iconName(KDecoration3::DecorationButtonType type, bool checked)
{
    using Type = KDecoration3::DecorationButtonType;
    switch (type) {
    case Type::Close: return available(QStringLiteral("window-close"));
    case Type::Maximize: return available(checked ? QStringLiteral("window-restore") : QStringLiteral("window-maximize"));
    case Type::Minimize: return available(QStringLiteral("window-minimize"));
    case Type::OnAllDesktops: return available(checked ? QStringLiteral("window-unpin") : QStringLiteral("window-pin"));
    case Type::Shade: return available(checked ? QStringLiteral("window-unshade") : QStringLiteral("window-shade"));
    case Type::KeepAbove: return available(QStringLiteral("window-keep-above"));
    case Type::KeepBelow: return available(QStringLiteral("window-keep-below"));
    case Type::ApplicationMenu: return available(QStringLiteral("application-menu"));
    case Type::ContextHelp: return available(QStringLiteral("help-contextual"));
#if HAVE_EXCLUDE_FROM_CAPTURE
    case Type::ExcludeFromCapture: return available(QStringLiteral("view-private"));
#endif
    default: return {};
    }
}

// Paints the theme icon centred in rect. Symbolic icons take `color` through
// KIconLoader's palette; with forceColor every icon is recoloured, keeping only
// its shape (alpha). Returns false when the theme has no such icon.
inline bool paint(QPainter *painter, const QRectF &rect, qreal devicePixelRatio,
                  KDecoration3::DecorationButtonType type, bool checked, QColor color, bool forceColor)
{
    const QString name = iconName(type, checked);
    if (name.isEmpty() || rect.isEmpty()) return false;

    // The colour's alpha (dimmed inactive icons) goes through the painter.
    const qreal alpha = color.alphaF();
    color.setAlphaF(1.0);

    auto *loader = KIconLoader::global();
    const QPalette previous = loader->customPalette();
    QPalette palette = previous;
    palette.setColor(QPalette::WindowText, color);
    loader->setCustomPalette(palette);
    const int pixels = qMax(1, qRound(rect.width() * devicePixelRatio));
    QPixmap pixmap = loader->loadIcon(name, KIconLoader::NoGroup, pixels);
    if (previous == QPalette()) loader->resetPalette();
    else loader->setCustomPalette(previous);
    if (pixmap.isNull()) return false;

    painter->save();
    painter->setOpacity(painter->opacity() * alpha);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    if (forceColor) {
        QImage image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < image.height(); ++y) {
            auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                line[x] = qRgba(color.red(), color.green(), color.blue(), qAlpha(line[x]));
            }
        }
        painter->drawImage(rect, image);
    } else {
        painter->drawPixmap(rect, pixmap, pixmap.rect());
    }
    painter->restore();
    return true;
}

} // namespace ThemeIcons
} // namespace Material
