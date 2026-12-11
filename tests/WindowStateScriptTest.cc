// SPDX-License-Identifier: GPL-2.0-or-later
#include "WindowStateScript.h"
#include "DecorationTestBackend.h"
#include <KDecoration3/Decoration>
#include <QDBusConnection>
#include <QJSEngine>
#include <QPointer>
#include <QTest>
#include <QUuid>

class TestDecoration : public KDecoration3::Decoration {
public:
    TestDecoration(QObject *owner, MaterialTest::Bridge *bridge)
        : Decoration(owner, {QVariantMap{{QStringLiteral("bridge"),
            QVariant::fromValue<KDecoration3::DecorationBridge *>(bridge)}}}) {}
    using KDecoration3::Decoration::setTitleBar;
    bool init() override { return true; }
    void paint(QPainter *, const QRectF &) override {}
};

class DecorationDestroyer : public QObject {
    Q_OBJECT
public:
    QPointer<TestDecoration> decoration;
    Q_INVOKABLE void destroyDecoration() { delete decoration.data(); }
};

class WindowStateScriptTest : public QObject {
    Q_OBJECT
    std::unique_ptr<QObject> scripting;
    QJSEngine *engine = nullptr;
    QObject window;
    MaterialTest::Bridge bridge;
    void evaluate(const QString &code) {
        const auto result = engine->evaluate(code);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
    }
private slots:
    void init() {
        scripting = std::make_unique<QObject>();
        QVERIFY(QDBusConnection::sessionBus().registerObject("/Scripting", scripting.get()));
        auto *unrelated = new QJSEngine(scripting.get());
        unrelated->evaluate("var materialTiling = null;");
        engine = new QJSEngine(scripting.get());
        evaluate("var materialTiling = undefined;");
        window.setObjectName("target-window");
        window.setProperty("internalId", QUuid::createUuid());
        window.setProperty("specialWindow", false);
    }
    void cleanup() {
        QDBusConnection::sessionBus().unregisterObject("/Scripting");
        scripting.reset();
    }
    void handlesMissingScripting() {
        TestDecoration valid(&window, &bridge);
        const QVariantMap state{{"version", 3}};
        evaluate("function materialRestoreWindowState() { return true; }");
        QCOMPARE(Material::restoreWindowStateImmediately(&valid, state), Material::WindowRestoreResult::Succeeded);
        QDBusConnection::sessionBus().unregisterObject("/Scripting");
        QCOMPARE(Material::restoreWindowStateImmediately(&valid, state), Material::WindowRestoreResult::Unavailable);
        QVERIFY(!Material::windowStateWorkspace());
    }
    void matchesSavedWindowStateWithoutRestoring() {
        TestDecoration valid(&window, &bridge);
        const QVariantMap state{{"version", 3}, {"desktopIds", QVariantList{"desktop-1"}}};
        evaluate("materialTiling = undefined;");
        QCOMPARE(Material::matchesSavedWindowState(&valid, state), Material::WindowRestoreResult::Unavailable);
        evaluate("materialTiling = function(window, state) { checked = state; return state.operation === 'matchWindowState'; };");
        QCOMPARE(Material::matchesSavedWindowState(&valid, state), Material::WindowRestoreResult::Succeeded);
        QCOMPARE(engine->evaluate("checked.desktopIds[0]").toString(), "desktop-1");
        QVERIFY(!state.contains("operation"));
        evaluate("materialTiling = function() { return false; };");
        QCOMPARE(Material::matchesSavedWindowState(&valid, state), Material::WindowRestoreResult::Failed);
        for (const auto &body : {QStringLiteral("return 'true';"), QStringLiteral("return undefined;"),
                                 QStringLiteral("throw new Error('matcher failed');")}) {
            evaluate("materialTiling = function() { " + body + " };");
            QCOMPARE(Material::matchesSavedWindowState(&valid, state), Material::WindowRestoreResult::Unavailable);
        }
    }
    void restoresFixedSizeWindowsSynchronously() {
        TestDecoration valid(&window, &bridge);
        valid.setTitleBar(QRectF(0, 0, 640, 32.5));
        bridge.client->setResizeable(false);
        const QVariantMap state{{"version", 3}, {"desktopIds", QVariantList{"desktop-1"}}};
        QCOMPARE(Material::restoreWindowStateImmediately(&valid, state), Material::WindowRestoreResult::Unavailable);
        evaluate("function materialRestoreWindowState(window, state) { restored = state; ownerName = window.objectName; return true; }");
        QCOMPARE(Material::restoreWindowStateImmediately(&valid, state), Material::WindowRestoreResult::Succeeded);
        QCOMPARE(engine->globalObject().property("ownerName").toString(), "target-window");
        QCOMPARE(engine->evaluate("restored.titleBarHeight").toNumber(), 32.5);
        QCOMPARE(engine->evaluate("restored.desktopIds[0]").toString(), "desktop-1");
        QCOMPARE(engine->evaluate("restored.desktopIds.indexOf('desktop-1')").toInt(), 0);
        QVERIFY(!state.contains("titleBarHeight"));
        for (const auto &body : {QStringLiteral("return false;"), QStringLiteral("return undefined;"), QStringLiteral("throw new Error('invalid state');")}) {
            evaluate("materialRestoreWindowState = function() { " + body + " }; ");
            QCOMPARE(Material::restoreWindowStateImmediately(&valid, state), Material::WindowRestoreResult::Failed);
        }
        QCOMPARE(Material::prepareWindowStateImmediately(&valid, state), Material::WindowRestoreResult::Unavailable);
        evaluate("function materialPrepareWindowState(window, state) { return true; }");
        QCOMPARE(Material::prepareWindowStateImmediately(&valid, state), Material::WindowRestoreResult::Succeeded);
        for (const auto &body : {QStringLiteral("return false;"), QStringLiteral("return undefined;"), QStringLiteral("throw new Error('prepare failed');")}) {
            evaluate("materialPrepareWindowState = function() { " + body + " }; ");
            QCOMPARE(Material::prepareWindowStateImmediately(&valid, state), Material::WindowRestoreResult::Failed);
        }
        bridge.client->setResizeable(true);
    }
    void toleratesDecorationDestructionDuringRestore() {
        DecorationDestroyer destroyer;
        destroyer.decoration = new TestDecoration(&window, &bridge);
        QJSEngine::setObjectOwnership(&destroyer, QJSEngine::CppOwnership);
        engine->globalObject().setProperty("destroyer", engine->newQObject(&destroyer));
        evaluate("function materialRestoreWindowState() { destroyer.destroyDecoration(); return true; }");
        QCOMPARE(Material::restoreWindowStateImmediately(destroyer.decoration, {{"version", 3}}), Material::WindowRestoreResult::Succeeded);
        QVERIFY(destroyer.decoration.isNull());
    }
};
QTEST_MAIN(WindowStateScriptTest)
#include "WindowStateScriptTest.moc"
