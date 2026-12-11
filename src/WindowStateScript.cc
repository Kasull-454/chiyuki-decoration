// SPDX-License-Identifier: GPL-2.0-or-later
#include "WindowStateScript.h"

#include <KDecoration3/Decoration>
#include <KDecoration3/DecoratedWindow>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDebug>
#include <QJSEngine>
#include <QVariantMap>

namespace Material
{
class WindowStateScriptBridge : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    Q_INVOKABLE QVariantList quickTiles(QObject *manager) const
    {
        QVariantList result;
        if (!manager || !manager->inherits("KWin::TileManager")) return result;
        // The script restricts window membership while selecting a root;
        // Tile::manage() then rejects other desktops before changing them.
        for (auto *root : manager->children()) {
            if (!root->inherits("KWin::QuickRootTile")) continue;
            for (const auto &tile : root->property("tiles").toList()) {
                if (auto *object = tile.value<QObject *>()) {
                    QJSEngine::setObjectOwnership(object, QJSEngine::CppOwnership);
                    result.append(QVariant::fromValue(object));
                }
            }
        }
        return result;
    }
};

static QVariantMap windowStateRequest(KDecoration3::Decoration *decoration, const QVariantMap &state)
{
    auto request = state;
    // Runtime placement hint only; never persisted in the window's state.
    request.insert(QStringLiteral("titleBarHeight"), decoration ? decoration->titleBar().height() : 0);
    return request;
}

static QJSEngine *scriptEngine(const QString &name)
{
    // KWin owns these engines below its registered Scripting object. This
    // QObject hierarchy is an implementation detail, not a stable KWin API.
    auto *scripting = QDBusConnection::sessionBus().objectRegisteredAt(QStringLiteral("/Scripting"));
    if (scripting) {
        for (auto *engine : scripting->findChildren<QJSEngine *>()) {
            auto function = engine->globalObject().property(name);
            if (function.isCallable()) return engine;
        }
    }
    return {};
}

static QJSValue callScript(KDecoration3::Decoration *decoration, const QString &name, const QVariantMap &request, bool *available = nullptr)
{
    if (available) *available = true;
    if (!decoration || !decoration->parent()) return {};
    auto *engine = scriptEngine(name);
    if (!engine) {
        if (available) *available = false;
        return {};
    }
    auto function = engine->globalObject().property(name);
    static auto *stateBridge = new WindowStateScriptBridge(QCoreApplication::instance());
    QJSEngine::setObjectOwnership(stateBridge, QJSEngine::CppOwnership);
    engine->globalObject().setProperty(QStringLiteral("materialWindowStateBridge"), engine->newQObject(stateBridge));
    auto *owner = decoration->parent();
    QJSEngine::setObjectOwnership(owner, QJSEngine::CppOwnership);
    // Activation/tiling can destroy the decoration. Do not access it after
    // entering JavaScript; the KWin window is the actual operation target.
    auto result = function.call({engine->newQObject(owner), engine->toScriptValue(request)});
    if (result.isError()) {
        qWarning() << "Material script:" << result.toString();
        return {};
    }
    return result;
}

WindowRestoreResult matchesSavedWindowState(KDecoration3::Decoration *decoration, const QVariantMap &state)
{
    auto request = state;
    request.insert(QStringLiteral("operation"), QStringLiteral("matchWindowState"));
    bool available = false;
    const auto result = callScript(decoration, QStringLiteral("materialTiling"), request, &available);
    if (!available || !result.isBool()) return WindowRestoreResult::Unavailable;
    return result.toBool() ? WindowRestoreResult::Succeeded : WindowRestoreResult::Failed;
}

WindowRestoreResult restoreWindowStateImmediately(KDecoration3::Decoration *decoration, const QVariantMap &state)
{
    bool available = false;
    const auto result = callScript(decoration, QStringLiteral("materialRestoreWindowState"), windowStateRequest(decoration, state), &available);
    if (!available) return WindowRestoreResult::Unavailable;
    return result.isBool() && result.toBool() ? WindowRestoreResult::Succeeded : WindowRestoreResult::Failed;
}

WindowRestoreResult prepareWindowStateImmediately(KDecoration3::Decoration *decoration, const QVariantMap &state)
{
    bool available = false;
    const auto result = callScript(decoration, QStringLiteral("materialPrepareWindowState"), windowStateRequest(decoration, state), &available);
    if (!available) return WindowRestoreResult::Unavailable;
    return result.isBool() && result.toBool() ? WindowRestoreResult::Succeeded : WindowRestoreResult::Failed;
}

QObject *windowStateWorkspace()
{
    auto *scripting = QDBusConnection::sessionBus().objectRegisteredAt(QStringLiteral("/Scripting"));
    if (!scripting) return nullptr;
    for (auto *object : scripting->findChildren<QObject *>()) {
        if (object->inherits("KWin::WorkspaceWrapper")) return object;
    }
    return nullptr;
}

}
#include "WindowStateScript.moc"
