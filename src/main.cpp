#include <KGlobalAccel>
#include <LayerShellQt/Window>

#include <QAction>
#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QIcon>
#include <QKeySequence>
#include <QMenu>
#include <QPalette>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QtWebEngineQuick>

namespace {
constexpr auto serviceName = "io.github.danielsnadon.invisibilis";
constexpr auto objectPath = "/Navigator";
constexpr auto defaultShortcut = "Meta+Shift+I";

QUrl webUrl(const QString &input)
{
    const auto value = input.trimmed();
    if (value.isEmpty())
        return {};

    const QUrl explicitUrl(value);
    if ((explicitUrl.scheme() == "https" || explicitUrl.scheme() == "http")
        && !explicitUrl.host().isEmpty())
        return explicitUrl;

    if (!value.contains(QRegularExpression("\\s")) && !value.contains("://")) {
        const QUrl inferred("https://" + value);
        const auto host = inferred.host();
        if (inferred.isValid() && (host.contains('.') || host.contains(':') || host == "localhost"))
            return inferred;
    }

    return QUrl::fromEncoded("https://duckduckgo.com/?q=" + QUrl::toPercentEncoding(value));
}
}

class Navigator final : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.danielsnadon.invisibilis")
    Q_PROPERTY(int transparency READ transparency WRITE setTransparency NOTIFY transparencyChanged)
    Q_PROPERTY(bool stealth READ stealth NOTIFY stealthChanged)
    Q_PROPERTY(QString shortcut READ shortcut NOTIFY shortcutChanged)
    Q_PROPERTY(QString shortcutStatus READ shortcutStatus NOTIFY shortcutChanged)

public:
    explicit Navigator(QObject *parent = nullptr)
        : QObject(parent)
        , m_transparency(qBound(1, m_settings.value("opacity", 100).toInt(), 100))
        , m_stealth(m_settings.value("stealth", false).toBool())
    {
        m_shortcutAction.setObjectName("ToggleNavigator");
        m_shortcutAction.setText(QStringLiteral("Ostende vel cela   Показать или скрыть"));
        m_shortcutAction.setProperty("componentName", "invisibilis");
        m_shortcutAction.setProperty("componentDisplayName", "invisibilis");

        connect(&m_shortcutAction, &QAction::triggered, this, &Navigator::toggle);
        auto *accel = KGlobalAccel::self();
        const QKeySequence standard(defaultShortcut, QKeySequence::PortableText);
        accel->setDefaultShortcut(&m_shortcutAction, {standard});
        accel->setShortcut(&m_shortcutAction, {standard}, KGlobalAccel::Autoloading);

        m_tray.setIcon(QApplication::windowIcon());
        m_tray.setToolTip("invisibilis");
        m_trayMenu.addAction(QStringLiteral("Ostende vel cela    Показать / скрыть"), this, &Navigator::toggle);
        m_trayMenu.addAction(QStringLiteral("Plena visibilitas    Видимость 100%"), this, [this] {
            setTransparency(100);
            reveal();
        });
        m_trayMenu.addSeparator();
        m_trayMenu.addAction(QStringLiteral("Exi    Выход"), qApp, &QApplication::quit);
        m_tray.setContextMenu(&m_trayMenu);
        connect(&m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger)
                toggle();
        });

        m_edgeCooldown.setSingleShot(true);
        m_edgeCooldown.setInterval(420);
        connect(&m_edgeCooldown, &QTimer::timeout, this, &Navigator::updateEdge);
    }

    bool initialize(QQmlApplicationEngine &engine)
    {
        engine.setInitialProperties({{"bridge", QVariant::fromValue(static_cast<QObject *>(this))}});
        engine.load(QUrl("qrc:/qml/Browser.qml"));
        engine.load(QUrl("qrc:/qml/Edge.qml"));
        if (engine.rootObjects().size() != 2)
            return false;

        m_browser = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        m_edge = qobject_cast<QQuickWindow *>(engine.rootObjects().last());
        if (!m_browser || !m_edge)
            return false;

        using Layer = LayerShellQt::Window;
        auto *browserLayer = Layer::get(m_browser);
        browserLayer->setScope("invisibilis");
        browserLayer->setLayer(Layer::LayerTop);
        browserLayer->setAnchors(Layer::Anchors{Layer::AnchorLeft} | Layer::AnchorRight | Layer::AnchorTop | Layer::AnchorBottom);
        browserLayer->setExclusiveZone(0);
        browserLayer->setCloseOnDismissed(false);
        browserLayer->setKeyboardInteractivity(Layer::KeyboardInteractivityOnDemand);

        auto *edgeLayer = Layer::get(m_edge);
        edgeLayer->setScope("invisibilis-edge");
        edgeLayer->setLayer(Layer::LayerOverlay);
        edgeLayer->setAnchors(Layer::Anchors{Layer::AnchorLeft} | Layer::AnchorTop | Layer::AnchorBottom);
        edgeLayer->setMargins(QMargins(0, 28, 0, 28));
        edgeLayer->setExclusiveZone(-1);
        edgeLayer->setCloseOnDismissed(false);
        edgeLayer->setKeyboardInteractivity(Layer::KeyboardInteractivityNone);

        connect(qApp, &QGuiApplication::primaryScreenChanged, this, [this](QScreen *screen) {
            m_edge->setScreen(screen);
            m_browser->setScreen(screen);
            updateEdge();
        });
        connect(m_browser, &QWindow::activeChanged, this, [this] {
            if (m_browser->isActive()) {
                m_hadFocus = true;
            } else if (m_stealth && m_hadFocus && m_browser->isVisible()) {
                conceal();
            }
        });
        m_tray.show();
        return true;
    }

    int transparency() const { return m_transparency; }
    bool stealth() const { return m_stealth; }
    QString shortcut() const
    {
        const auto keys = KGlobalAccel::self()->shortcut(&m_shortcutAction);
        return keys.isEmpty() ? QString() : keys.first().toString(QKeySequence::PortableText);
    }
    QString shortcutStatus() const { return m_shortcutStatus; }

    void setTransparency(int value)
    {
        value = qBound(1, value, 100);
        if (m_transparency == value)
            return;
        m_transparency = value;
        m_settings.setValue("opacity", value);
        emit transparencyChanged();
    }

    Q_INVOKABLE QUrl resolve(const QString &input) const { return webUrl(input); }
    Q_INVOKABLE QString displayAddress(const QUrl &url) const
    {
        return url == QUrl("about:blank") ? QString() : url.toDisplayString();
    }

    Q_INVOKABLE void setStealth(bool enabled)
    {
        if (m_stealth == enabled)
            return;
        m_stealth = enabled;
        m_settings.setValue("stealth", enabled);
        emit stealthChanged();
        if (enabled)
            conceal();
        else
            updateEdge();
    }

    Q_INVOKABLE void setShortcut(const QString &text)
    {
        auto *accel = KGlobalAccel::self();
        const auto value = text.trimmed();
        const auto key = QKeySequence::fromString(value, QKeySequence::PortableText);
        if (!value.isEmpty() && (key.count() != 1 || key[0].key() == Qt::Key_unknown
                                 || key[0].keyboardModifiers() == Qt::NoModifier)) {
            m_shortcutStatus = "invalid";
        } else if (!key.isEmpty() && key.toString(QKeySequence::PortableText) != shortcut()
                   && !KGlobalAccel::isGlobalShortcutAvailable(key, "invisibilis")) {
            m_shortcutStatus = "busy";
        } else {
            const auto previous = accel->shortcut(&m_shortcutAction);
            const QList<QKeySequence> requested = key.isEmpty() ? QList<QKeySequence>() : QList<QKeySequence>{key};
            if (accel->setShortcut(&m_shortcutAction, requested, KGlobalAccel::NoAutoloading)
                && accel->shortcut(&m_shortcutAction) == requested) {
                m_shortcutStatus = "saved";
            } else {
                accel->setShortcut(&m_shortcutAction, previous, KGlobalAccel::NoAutoloading);
                m_shortcutStatus = "failed";
            }
        }
        emit shortcutChanged();
    }

    Q_INVOKABLE void conceal()
    {
        if (!m_browser->isVisible() || m_hiding)
            return;
        m_hiding = true;
        m_browser->setProperty("entered", false);
    }

    Q_INVOKABLE void finishConceal()
    {
        if (!m_hiding)
            return;
        m_hiding = false;
        m_hadFocus = false;
        m_browser->hide();
        m_edgeCooldown.start();
    }

    Q_INVOKABLE void revealFromEdge()
    {
        if (m_stealth && !m_browser->isVisible())
            reveal();
    }

    void start(const QString &input)
    {
        if (m_stealth && input.isEmpty()) {
            updateEdge();
        } else {
            Open(input);
        }
    }

public slots:
    Q_SCRIPTABLE void Open(const QString &input)
    {
        if (!m_browser)
            return;
        reveal();
        if (const auto url = webUrl(input); url.isValid() && !url.isEmpty())
            QMetaObject::invokeMethod(m_browser, "openAddress", Q_ARG(QVariant, QVariant::fromValue(url)));
    }

signals:
    void transparencyChanged();
    void stealthChanged();
    void shortcutChanged();

private:
    void reveal()
    {
        m_hiding = false;
        m_edgeCooldown.stop();
        m_edge->hide();
        m_browser->show();
        m_browser->setProperty("entered", true);
        m_browser->requestActivate();
    }

    void toggle()
    {
        if (m_browser->isVisible() && !m_hiding)
            conceal();
        else
            reveal();
    }

    void updateEdge()
    {
        m_edge->setVisible(m_stealth && !m_browser->isVisible() && !m_edgeCooldown.isActive());
    }

    QSettings m_settings;
    int m_transparency;
    bool m_stealth;
    QQuickWindow *m_browser = nullptr;
    QQuickWindow *m_edge = nullptr;
    bool m_hiding = false;
    bool m_hadFocus = false;
    QAction m_shortcutAction;
    QMenu m_trayMenu;
    QSystemTrayIcon m_tray;
    QTimer m_edgeCooldown;
    QString m_shortcutStatus;
};

int main(int argc, char **argv)
{
    QQuickWindow::setDefaultAlphaBuffer(true);
    QtWebEngineQuick::initialize();
    QApplication app(argc, argv);
    app.setApplicationName("invisibilis");
    app.setOrganizationName("invisibilis");
    app.setDesktopFileName("invisibilis");
    app.setQuitOnLastWindowClosed(false);
    app.setWindowIcon(QIcon(":/assets/invisibilis.png"));

    if (!app.platformName().startsWith("wayland")) {
        qCritical("Sessio Wayland necessaria est. / Требуется сеанс Wayland.");
        return 1;
    }

    const auto input = app.arguments().value(1);
    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected() && !bus.registerService(serviceName)) {
        auto message = QDBusMessage::createMethodCall(serviceName, objectPath, serviceName, "Open");
        message << input;
        return bus.call(message, QDBus::Block, 3000).type() == QDBusMessage::ReplyMessage ? 0 : 1;
    }

    app.setStyle("Fusion");
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#101316"));
    palette.setColor(QPalette::WindowText, QColor("#dce0e4"));
    palette.setColor(QPalette::Base, QColor("#171b20"));
    palette.setColor(QPalette::Text, QColor("#dce0e4"));
    palette.setColor(QPalette::Button, QColor("#171b20"));
    palette.setColor(QPalette::ButtonText, QColor("#dce0e4"));
    palette.setColor(QPalette::Highlight, QColor("#516975"));
    app.setPalette(palette);
    QQuickStyle::setStyle("Basic");

    Navigator navigator;
    QQmlApplicationEngine engine;
    if (!navigator.initialize(engine))
        return 1;
    bus.registerObject(objectPath, &navigator, QDBusConnection::ExportScriptableSlots);
    navigator.start(input);
    return app.exec();
}

#include "main.moc"
