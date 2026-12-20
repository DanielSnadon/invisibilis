#ifdef _WIN32
#include "WindowsShortcut.h"
#include <QCursor>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QStandardPaths>
#else
#include <KGlobalAccel>
#include <LayerShellQt/Window>
#include <QDBusConnection>
#include <QDBusMessage>
#endif

#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QKeySequence>
#include <QMenu>
#include <QPalette>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegion>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QStyleHints>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QtWebEngineQuick>

#include <cstdio>
#include <cstring>

namespace {
#ifdef _WIN32
constexpr auto defaultShortcut = "Ctrl+Alt+I";
#else
constexpr auto serviceName = "io.github.danielsnadon.invisibilis";
constexpr auto objectPath = "/Navigator";
constexpr auto defaultShortcut = "Meta+Shift+I";
#endif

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
    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY darkThemeChanged)
    Q_PROPERTY(bool stealth READ stealth NOTIFY stealthChanged)
    Q_PROPERTY(QString shortcut READ shortcut NOTIFY shortcutChanged)
    Q_PROPERTY(QString shortcutStatus READ shortcutStatus NOTIFY shortcutChanged)
    Q_PROPERTY(QRect frame READ frame NOTIFY frameChanged)
    Q_PROPERTY(QStringList sessionUrls READ sessionUrls CONSTANT)
    Q_PROPERTY(int sessionIndex READ sessionIndex CONSTANT)
    Q_PROPERTY(QString shortcutExample READ shortcutExample CONSTANT)

public:
    explicit Navigator(QObject *parent = nullptr)
        : QObject(parent)
        , m_transparency(qBound(1, m_settings.value("opacity", 100).toInt(), 100))
        , m_darkTheme(m_settings.value("darkTheme", true).toBool())
        , m_stealth(m_settings.value("stealth", false).toBool())
        , m_relativeFrame(m_settings.value("window/frame", QRectF(0, 0, 1, 1)).toRectF())
    {
        applyTheme();

#ifdef _WIN32
        const auto stored = m_settings.value("shortcut", defaultShortcut).toString();
        m_windowsShortcut.setShortcut(QKeySequence::fromString(stored, QKeySequence::PortableText));
        m_edgePoll.setInterval(75);
        connect(&m_edgePoll, &QTimer::timeout, this, &Navigator::pollEdge);
#else
        m_shortcutAction.setObjectName("ToggleNavigator");
        m_shortcutAction.setText(QStringLiteral("Ostende vel cela   Показать или скрыть"));
        m_shortcutAction.setProperty("componentName", "invisibilis");
        m_shortcutAction.setProperty("componentDisplayName", "invisibilis");

        connect(&m_shortcutAction, &QAction::triggered, this, &Navigator::toggle);
        auto *accel = KGlobalAccel::self();
        const QKeySequence standard(defaultShortcut, QKeySequence::PortableText);
        accel->setDefaultShortcut(&m_shortcutAction, {standard});
        accel->setShortcut(&m_shortcutAction, {standard}, KGlobalAccel::Autoloading);
#endif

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
        if (engine.rootObjects().size() != 1)
            return false;

        m_browser = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        if (!m_browser)
            return false;

        connect(m_browser, &QWindow::widthChanged, this, &Navigator::updateFrame);
        connect(m_browser, &QWindow::heightChanged, this, &Navigator::updateFrame);
        updateFrame();

#ifdef _WIN32
        auto placeOnPrimaryScreen = [this](QScreen *screen) {
            if (m_screenConnection)
                disconnect(m_screenConnection);
            m_browser->setScreen(screen);
            m_browser->setGeometry(screen->availableGeometry());
            m_screenConnection = connect(screen, &QScreen::availableGeometryChanged, m_browser,
                                         [this](const QRect &area) { m_browser->setGeometry(area); });
        };
        placeOnPrimaryScreen(qApp->primaryScreen());
        connect(qApp, &QGuiApplication::primaryScreenChanged, this, placeOnPrimaryScreen);
#else
        engine.load(QUrl("qrc:/qml/Edge.qml"));
        if (engine.rootObjects().size() != 2)
            return false;
        m_edge = qobject_cast<QQuickWindow *>(engine.rootObjects().last());
        if (!m_edge)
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
#endif
        connect(m_browser, &QWindow::activeChanged, this, [this] {
            if (m_browser->isActive()) {
                m_hadFocus = true;
            } else if (m_stealth && m_hadFocus && m_browser->isVisible()
                       && !m_browser->property("geometryEditing").toBool()) {
                conceal();
            }
        });
        m_tray.show();
        return true;
    }

    int transparency() const { return m_transparency; }
    bool darkTheme() const { return m_darkTheme; }

    void setDarkTheme(bool dark)
    {
        if (m_darkTheme == dark)
            return;

        m_darkTheme = dark;
        m_settings.setValue("darkTheme", dark);
        applyTheme();
        emit darkThemeChanged();
    }

    bool stealth() const { return m_stealth; }
    QString shortcut() const
    {
#ifdef _WIN32
        return m_windowsShortcut.shortcut();
#else
        const auto keys = KGlobalAccel::self()->shortcut(&m_shortcutAction);
        return keys.isEmpty() ? QString() : keys.first().toString(QKeySequence::PortableText);
#endif
    }
    QString shortcutStatus() const { return m_shortcutStatus; }
    QRect frame() const { return m_frame; }
    QString shortcutExample() const { return QString::fromLatin1(defaultShortcut); }
    QStringList sessionUrls() const { return m_settings.value("session/urls").toStringList(); }
    int sessionIndex() const { return m_settings.value("session/active", 0).toInt(); }

    Q_INVOKABLE void storeSession(QStringList urls, int active)
    {
        for (auto &entry : urls) {
            const QUrl url(entry);
            if (!url.isValid() || (url.scheme() != "http" && url.scheme() != "https"))
                entry = "about:blank";
        }
        m_settings.setValue("session/urls", urls);
        m_settings.setValue("session/active", active);
    }

    Q_INVOKABLE void dragFrame(const QRect &initial, const QPoint &delta, int edges)
    {
        const auto bounds = m_browser->size();
        const auto minimum = minimumFrameSize();
        if (bounds.isEmpty() || !QRect(QPoint(), bounds).contains(initial)
            || initial.width() < minimum.width() || initial.height() < minimum.height())
            return;
        int left = initial.x();
        int top = initial.y();
        int right = left + initial.width();
        int bottom = top + initial.height();

        if (edges == 0) {
            left = qBound(0, left + delta.x(), bounds.width() - initial.width());
            top = qBound(0, top + delta.y(), bounds.height() - initial.height());
            right = left + initial.width();
            bottom = top + initial.height();
        } else {
            if (edges & Qt::LeftEdge)
                left = qBound(0, left + delta.x(), right - minimum.width());
            if (edges & Qt::RightEdge)
                right = qBound(left + minimum.width(), right + delta.x(), bounds.width());
            if (edges & Qt::TopEdge)
                top = qBound(0, top + delta.y(), bottom - minimum.height());
            if (edges & Qt::BottomEdge)
                bottom = qBound(top + minimum.height(), bottom + delta.y(), bounds.height());
        }

        m_relativeFrame = QRectF(qreal(left) / bounds.width(), qreal(top) / bounds.height(),
                                 qreal(right - left) / bounds.width(), qreal(bottom - top) / bounds.height());
        updateFrame();
    }

    Q_INVOKABLE void storeFrame()
    {
        m_settings.setValue("window/frame", m_relativeFrame);
    }

    Q_INVOKABLE void resetFrame()
    {
        m_relativeFrame = QRectF(0, 0, 1, 1);
        updateFrame();
        storeFrame();
    }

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
        const auto value = text.trimmed();
        const auto key = QKeySequence::fromString(value, QKeySequence::PortableText);
        if (!value.isEmpty() && (key.count() != 1 || key[0].key() == Qt::Key_unknown
                                 || key[0].keyboardModifiers() == Qt::NoModifier)) {
            m_shortcutStatus = "invalid";
#ifdef _WIN32
        } else {
            m_shortcutStatus = m_windowsShortcut.setShortcut(key);
            if (m_shortcutStatus == "saved")
                m_settings.setValue("shortcut", shortcut());
#else
        } else if (!key.isEmpty() && key.toString(QKeySequence::PortableText) != shortcut()
                   && !KGlobalAccel::isGlobalShortcutAvailable(key, "invisibilis")) {
            m_shortcutStatus = "busy";
        } else {
            auto *accel = KGlobalAccel::self();
            const auto previous = accel->shortcut(&m_shortcutAction);
            const QList<QKeySequence> requested = key.isEmpty() ? QList<QKeySequence>() : QList<QKeySequence>{key};
            if (accel->setShortcut(&m_shortcutAction, requested, KGlobalAccel::NoAutoloading)
                && accel->shortcut(&m_shortcutAction) == requested) {
                m_shortcutStatus = "saved";
            } else {
                accel->setShortcut(&m_shortcutAction, previous, KGlobalAccel::NoAutoloading);
                m_shortcutStatus = "failed";
            }
#endif
        }
        emit shortcutChanged();
    }

    Q_INVOKABLE void conceal()
    {
        if (!m_browser->isVisible())
            return;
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
    void darkThemeChanged();
    void stealthChanged();
    void shortcutChanged();
    void frameChanged();

private:
    void applyTheme()
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        QApplication::styleHints()->setColorScheme(m_darkTheme ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
#endif
        QPalette palette;
        palette.setColor(QPalette::Window, QColor(m_darkTheme ? "#111418" : "#f7f8fa"));
        palette.setColor(QPalette::Base, QColor(m_darkTheme ? "#1b2227" : "#ffffff"));
        palette.setColor(QPalette::AlternateBase, QColor(m_darkTheme ? "#192025" : "#e4e9ed"));
        palette.setColor(QPalette::Button, QColor(m_darkTheme ? "#273037" : "#dce4ea"));
        palette.setColor(QPalette::Mid, QColor(m_darkTheme ? "#61717a" : "#85939e"));
        palette.setColor(QPalette::Dark, QColor(m_darkTheme ? "#2a373f" : "#cdd9e2"));
        palette.setColor(QPalette::Highlight, QColor(m_darkTheme ? "#516975" : "#416578"));
        palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));

        const QColor foreground(m_darkTheme ? "#dce1e6" : "#1d2933");
        palette.setColor(QPalette::Text, foreground);
        palette.setColor(QPalette::ButtonText, foreground);
        palette.setColor(QPalette::WindowText, foreground);
        palette.setColor(QPalette::PlaceholderText, QColor(m_darkTheme ? "#85939b" : "#586973"));
        palette.setColor(QPalette::ToolTipBase, palette.color(QPalette::Base));
        palette.setColor(QPalette::ToolTipText, foreground);
        QApplication::setPalette(palette);
    }

    QSize minimumFrameSize() const
    {
        return m_browser->size().boundedTo(QSize(540, 300));
    }

    void updateFrame()
    {
        const auto bounds = m_browser->size();
        if (bounds.isEmpty())
            return;

        const auto minimum = minimumFrameSize();
        const int width = qBound(minimum.width(), qRound(m_relativeFrame.width() * bounds.width()), bounds.width());
        const int height = qBound(minimum.height(), qRound(m_relativeFrame.height() * bounds.height()), bounds.height());
        const int x = qBound(0, qRound(m_relativeFrame.x() * bounds.width()), bounds.width() - width);
        const int y = qBound(0, qRound(m_relativeFrame.y() * bounds.height()), bounds.height() - height);
        const QRect frame(x, y, width, height);
        m_browser->setMask(frame.size() == bounds ? QRegion() : QRegion(frame));
        if (frame == m_frame)
            return;

        m_frame = frame;
        emit frameChanged();
    }

    void reveal()
    {
        m_edgeCooldown.stop();
#ifdef _WIN32
        m_edgePoll.stop();
        m_edgeSamples = 0;
#else
        m_edge->hide();
#endif
        m_browser->show();
        m_browser->requestActivate();
    }

    void toggle()
    {
        if (m_browser->isVisible())
            conceal();
        else
            reveal();
    }

    void updateEdge()
    {
        const bool armed = m_stealth && !m_browser->isVisible() && !m_edgeCooldown.isActive();
#ifdef _WIN32
        if (armed) {
            if (!m_edgePoll.isActive())
                m_edgePoll.start();
        } else {
            m_edgePoll.stop();
            m_edgeSamples = 0;
        }
#else
        m_edge->setVisible(armed);
#endif
    }

#ifdef _WIN32
    void pollEdge()
    {
        const auto screen = qApp->primaryScreen()->geometry();
        const auto cursor = QCursor::pos();
        const QRect edge(screen.left(), screen.top() + 28, 3, qMax(0, screen.height() - 56));
        m_edgeSamples = edge.contains(cursor) ? m_edgeSamples + 1 : 0;
        if (m_edgeSamples >= 3)
            revealFromEdge();
    }
#endif

    QSettings m_settings;
    int m_transparency;
    bool m_darkTheme;
    bool m_stealth;
    QRectF m_relativeFrame;
    QRect m_frame;
    QQuickWindow *m_browser = nullptr;
#ifdef _WIN32
    WindowsShortcut m_windowsShortcut{[this] { toggle(); }};
    QTimer m_edgePoll;
    QMetaObject::Connection m_screenConnection;
    int m_edgeSamples = 0;
#else
    QQuickWindow *m_edge = nullptr;
    QAction m_shortcutAction;
#endif
    bool m_hadFocus = false;
    QMenu m_trayMenu;
    QSystemTrayIcon m_tray;
    QTimer m_edgeCooldown;
    QString m_shortcutStatus;
};

int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--version") == 0) {
        std::puts("invisibilis " INVISIBILIS_VERSION);
        return 0;
    }

    QQuickWindow::setDefaultAlphaBuffer(true);
    QtWebEngineQuick::initialize();
    QApplication app(argc, argv);
    app.setApplicationName("invisibilis");
    app.setApplicationVersion(INVISIBILIS_VERSION);
    app.setOrganizationName("invisibilis");
    app.setDesktopFileName("invisibilis");
    app.setQuitOnLastWindowClosed(false);
    app.setWindowIcon(QIcon(":/assets/invisibilis.png"));

    const auto input = app.arguments().value(1);
#ifdef _WIN32
    const auto instanceName = "invisibilis-" + qEnvironmentVariable("USERNAME");
    QLockFile instanceLock(QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                           + '/' + instanceName + ".lock");
    if (!instanceLock.tryLock()) {
        QLocalSocket socket;
        socket.connectToServer(instanceName);
        if (!socket.waitForConnected(2000))
            return 1;
        const auto message = QUrl::toPercentEncoding(input) + '\n';
        if (socket.write(message) != message.size())
            return 1;
        return socket.bytesToWrite() == 0 || socket.waitForBytesWritten(2000) ? 0 : 1;
    }
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server.listen(instanceName)) {
        qCritical("Altera instantia aperiri non potest. / Не удалось зарегистрировать экземпляр приложения.");
        return 1;
    }
#else
    if (!app.platformName().startsWith("wayland")) {
        qCritical("Sessio Wayland necessaria est. / Требуется сеанс Wayland.");
        return 1;
    }

    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected() && !bus.registerService(serviceName)) {
        auto message = QDBusMessage::createMethodCall(serviceName, objectPath, serviceName, "Open");
        message << input;
        return bus.call(message, QDBus::Block, 3000).type() == QDBusMessage::ReplyMessage ? 0 : 1;
    }

#endif

    app.setStyle("Fusion");
    QQuickStyle::setStyle("Basic");

    Navigator navigator;
    QQmlApplicationEngine engine;
    if (!navigator.initialize(engine))
        return 1;
#ifdef _WIN32
    QObject::connect(&server, &QLocalServer::newConnection, &navigator, [&] {
        auto *socket = server.nextPendingConnection();
        const auto deliver = [socket, &navigator] {
            if (!socket->canReadLine())
                return;
            navigator.Open(QString::fromUtf8(QByteArray::fromPercentEncoding(socket->readLine().trimmed())));
            socket->disconnectFromServer();
        };
        QObject::connect(socket, &QLocalSocket::readyRead, &navigator, deliver);
        QObject::connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        deliver();
    });
#else
    bus.registerObject(objectPath, &navigator, QDBusConnection::ExportScriptableSlots);
#endif
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &engine, [&engine] {
        QMetaObject::invokeMethod(engine.rootObjects().first(), "saveSession");
    });
    navigator.start(input);
    return app.exec();
}

#include "main.moc"
