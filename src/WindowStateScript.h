// SPDX-License-Identifier: GPL-2.0-or-later
// Calls into the companion KWin script that saves and restores window state.
#pragma once
#include <QVariantMap>
class QObject;

namespace KDecoration3
{
class Decoration;
}
namespace Material
{
QObject *windowStateWorkspace();
enum class WindowRestoreResult { Unavailable, Failed, Succeeded };
WindowRestoreResult restoreWindowStateImmediately(KDecoration3::Decoration *decoration, const QVariantMap &state);
WindowRestoreResult prepareWindowStateImmediately(KDecoration3::Decoration *decoration, const QVariantMap &state);
WindowRestoreResult matchesSavedWindowState(KDecoration3::Decoration *decoration, const QVariantMap &state);
}
