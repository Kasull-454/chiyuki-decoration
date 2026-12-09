// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "CustomTilingLayout.h"
#include <QMenu>
#include <QVector>

class QLabel;

namespace Material
{

class TilingZoneButton;

// Logical edges, independent of the KWin API and screen coordinates.
struct TilingZone {
    QRectF rect;
    Qt::Edges edges;
    QString label;
    QString customTileId = {};
};

class TilingPopup : public QMenu
{
    Q_OBJECT
public:
    explicit TilingPopup(QWidget *parent = nullptr);
    // Layouts in the MouseTiler-style text format, see TilingLayoutParser.h.
    void setLayouts(const QString &text, int columns);
    void setCustomLayout(const CustomTilingLayout &layout);
    void setZoneCornerRadius(qreal radius);
    void setSquareCornersTiled(bool enabled);
    void setAnimationSettings(bool enabled, int duration);

signals:
    void zoneSelected(Qt::Edges edges);
    void customZoneSelected(const QString &tileId);
    // A zone that is not a native quick tile, normalized to the work area.
    void rectSelected(const QRectF &zone);
    void keyboardNavigationStarted();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    TilingZoneButton *createZone(QWidget *preview, const TilingZone &zone);
    bool handleKeyPress(QKeyEvent *event);
    void selectKeyboardButton(int index);
    void updateButtonOrder();

    QVector<TilingZoneButton *> m_buttons;
    QVector<QWidget *> m_previews;
    QString m_layoutsKey;
    QWidget *m_customPreview = nullptr;
    QLabel *m_customPlaceholder = nullptr;
    qreal m_zoneCornerRadius = 6;
    bool m_squareCornersTiled = false;
    bool m_animationsEnabled = true;
    int m_animationDuration = 250;
    int m_keyboardIndex = -1;
    bool m_waitingForRelease = false;
};

}
