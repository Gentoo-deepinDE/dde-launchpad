// SPDX-FileCopyrightText: 2023 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "launchercontroller.h"

#include <QDir>
#include <QTimer>
#include <QSettings>
#include <QStandardPaths>
#include <DGuiApplicationHelper>
#include <QCommandLineParser>
#include <launcher1adaptor.h>
#include <QDBusMessage>
#include <QDBusConnection>
#include <QDBusVariant>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QUrl>
#include <unistd.h>

#include <DConfig>

#ifdef HAVE_DDE_API_EVENTLOGGER
#include <dde-api/eventlogger.hpp>
#endif

#include <private/qguiapplication_p.h>

DGUI_USE_NAMESPACE

namespace {
Q_LOGGING_CATEGORY(logController, "org.deepin.dde.launchpad.controller")

constexpr qint64 EVENT_LOGGER_LAUNCHPAD_MODE = 1000610012;

void logLaunchpadMode(const QString &mode, const char *description)
{
#ifdef HAVE_DDE_API_EVENTLOGGER
    DDE_EventLogger::EventLogger::instance().writeEventLog(
        DDE_EventLogger::EventLoggerData(EVENT_LOGGER_LAUNCHPAD_MODE, QStringLiteral("launchpad_config"), {
            {QStringLiteral("launchpad_mode"), mode}
        }));
#endif
    qCInfo(logController) << "EventLogger: launchpad mode" << description << ":" << mode;
}
}

LauncherController::LauncherController(QObject *parent)
    : QObject(parent)
    , optShow(QStringList{"s", "show"}, tr("Show launcher (hidden by default)"))
    , optToggle(QStringList{"t", "toggle"}, tr("Toggle launcher visibility"))
    , m_timer(new QTimer(this))
    , m_launcher1Adaptor(new Launcher1Adaptor(this))
    , m_visible(false)
{
    // TODO: settings should be managed in somewhere else.
    const QString settingBasePath(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
    const QString settingPath(QDir(settingBasePath).absoluteFilePath("settings.ini"));
    QSettings settings(settingPath, QSettings::NativeFormat);

    m_currentFrame = settings.value("current_frame", "WindowedFrame").toString();
    qCInfo(logController) << "Current frame mode:" << m_currentFrame;

    logLaunchpadMode(m_currentFrame, "on startup");

    m_launchpadConfig = Dtk::Core::DConfig::create("org.deepin.dde.shell", "org.deepin.ds.launchpad", QString(), this);
    if (m_launchpadConfig && m_launchpadConfig->isValid()) {
        m_fullscreenVerticalScroll = m_launchpadConfig->value("fullscreenVerticalScroll", false).toBool();
        m_fullscreenSortMode = m_launchpadConfig->value("fullscreenSortMode", 0).toInt();
        if (m_fullscreenSortMode < 0 || m_fullscreenSortMode > 2)
            m_fullscreenSortMode = 0;
        connect(m_launchpadConfig, &Dtk::Core::DConfig::valueChanged, this, [this](const QString &key) {
            if (key == QLatin1String("fullscreenVerticalScroll")) {
                const bool vertical = m_launchpadConfig->value(key, false).toBool();
                if (vertical != m_fullscreenVerticalScroll) {
                    m_fullscreenVerticalScroll = vertical;
                    emit fullscreenVerticalScrollChanged();
                }
            } else if (key == QLatin1String("fullscreenSortMode")) {
                int mode = m_launchpadConfig->value(key, 0).toInt();
                if (mode < 0 || mode > 2)
                    mode = 0;
                if (mode != m_fullscreenSortMode) {
                    m_fullscreenSortMode = mode;
                    emit fullscreenSortModeChanged();
                }
            }
        });
    } else {
        qCWarning(logController) << "Launchpad DConfig unavailable, using default fullscreen settings";
    }

    // Interval set to 500=>1000ms for issue https://github.com/linuxdeepin/developer-center/issues/8137
    m_timer->setInterval(1000);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, [this] {
        if (m_pendingHide) {
            m_pendingHide = false;
            setVisible(false);
        }
    });

    connect(DGuiApplicationHelper::instance(), &DGuiApplicationHelper::newProcessInstance,
            this, [this](qint64 pid, const QStringList & args) {
        Q_UNUSED(pid)

        QCommandLineParser parser;

        parser.addOption(optShow);
        parser.addOption(optToggle);
        parser.parse(args);

        if (parser.isSet(optShow)) {
            setVisible(true);
        } else if (parser.isSet(optToggle)) {
            setVisible(!visible());
        }
    });

    // for dbus adapter signals.
    connect(this, &LauncherController::visibleChanged, this, [this](bool isVisible){
        if (isVisible) {
            emit Shown();
        } else {
            emit Closed();
        }
        emit VisibleChanged(isVisible);
    });
}

void LauncherController::Exit()
{
    qApp->quit();
}

void LauncherController::Hide()
{
    setVisible(false);
}

void LauncherController::Show()
{
    setVisible(true);
}

void LauncherController::ShowByMode(qlonglong in0)
{
    Q_UNUSED(in0)
    // the original launcher implementation did nothing while calling this dbus API
    // I guess we can deprecate this API.
}

void LauncherController::Toggle()
{
    if (m_timer->isActive()) {
        qDebug() << "hit";
        m_pendingHide = false;
        m_timer->stop();
        return;
    }
    setVisible(!visible());
}

LauncherController::~LauncherController()
{

}

bool LauncherController::visible() const
{
    return m_visible;
}

void LauncherController::setVisible(bool visible)
{
    if (!visible && m_showPending) {
        m_showPending = false;
        return;
    }

    if (visible == m_visible || (visible && m_showPending)) return;

    if (visible && QGuiApplicationPrivate::popupCount() > 0) {
        m_showPending = true;
        closeAllPopups();

        // Let Qt finish hiding the current popup and release the Wayland
        // popup grab before the launcher window is mapped.
        QTimer::singleShot(0, this, [this] {
            if (!m_showPending) {
                return;
            }

            m_showPending = false;
            setVisible(true);
        });
        return;
    }

    m_visible = visible;

    emit visibleChanged(m_visible);
}

bool LauncherController::isFullScreenFrame() const
{
    return m_currentFrame == QStringLiteral("FullscreenFrame");
}

QString LauncherController::currentFrame() const
{
    return m_currentFrame;
}

void LauncherController::setCurrentFrame(const QString &frame)
{
    if (m_currentFrame == frame) return;

    const QString settingBasePath(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
    const QString settingPath(QDir(settingBasePath).absoluteFilePath("settings.ini"));
    QSettings settings(settingPath, QSettings::NativeFormat);

    settings.setValue("current_frame", frame);

    m_currentFrame = frame;
    qDebug() << "set current frame:" << m_currentFrame;

    logLaunchpadMode(m_currentFrame, "changed to");

    m_pendingHide = false;
    m_timer->start();
    emit currentFrameChanged();
}

QString LauncherController::currentScreen() const
{
    return m_currentScreen;
}

bool LauncherController::fullscreenVerticalScroll() const
{
    return m_fullscreenVerticalScroll;
}

void LauncherController::setFullscreenVerticalScroll(bool vertical)
{
    if (m_fullscreenVerticalScroll == vertical)
        return;
    m_fullscreenVerticalScroll = vertical;
    if (m_launchpadConfig && m_launchpadConfig->isValid())
        m_launchpadConfig->setValue("fullscreenVerticalScroll", vertical);
    emit fullscreenVerticalScrollChanged();
}

int LauncherController::fullscreenSortMode() const
{
    return m_fullscreenSortMode;
}

void LauncherController::setFullscreenSortMode(int mode)
{
    if (mode < 0 || mode > 2)
        mode = 0;
    if (m_fullscreenSortMode == mode)
        return;
    m_fullscreenSortMode = mode;
    if (m_launchpadConfig && m_launchpadConfig->isValid())
        m_launchpadConfig->setValue("fullscreenSortMode", mode);
    emit fullscreenSortModeChanged();
}

void LauncherController::setCurrentScreen(const QString &screen)
{
    if (m_currentScreen == screen) return;

    m_currentScreen = screen;
    qCInfo(logController) << "Current screen changed to:" << m_currentScreen;
    emit currentScreenChanged();
}

// We need to hide the launcher when it lost focus, but clicking the launcher icon on the taskbar/dock will also trigger
// `Toggle()`, which will show the launcher even if it just get hid caused by losting focus. Thus, we added a timer to
// mark it as we just hide it, and check if the timer is running while calling `Toggle()`. This function will do nothing
// if it's already hidden (`Toggle()` get triggered before `hideWithTimer()` get called).
void LauncherController::hideWithTimer()
{
    if (visible()) {
        if (m_timer->isActive()) {
            m_pendingHide = true;
            return;
        }
        if (m_avoidHide) {
            qDebug() << "hide with timer";
            setVisible(false);
        }
    }
}

void LauncherController::cancelHide()
{
    m_pendingHide = false;
}

QFont LauncherController::adjustFontWeight(const QFont &f, QFont::Weight weight)
{
    QFont font(f);
    font.setWeight(weight);
    return font;
}

void LauncherController::closeAllPopups()
{
    QGuiApplicationPrivate *qAppPrivate = QGuiApplicationPrivate::instance();
    Q_ASSERT(qAppPrivate);
    qAppPrivate->closeAllPopups();
}

void LauncherController::setAvoidHide(bool avoidHide)
{
    m_avoidHide = avoidHide;
}

void LauncherController::showHelp()
{
    // 由于当前只有调用 “启动器”，才能跳转到帮助文档的启动器目录。使用launcher 以及launchpad等字段，无法跳转到启动器目录。
    QString helpTitle = "启动器";
    
    const QString &dmanInterface = "com.deepin.Manual.Open";
    QDBusMessage message = QDBusMessage::createMethodCall(dmanInterface, "/com/deepin/Manual/Open", dmanInterface, "OpenTitle");
    message << "dde" << helpTitle;
    QDBusConnection::sessionBus().asyncCall(message);
}

//首次从全屏切换到窗口时候，会出现焦点丢失抖动问题，从而导致启动器窗口不显示，所以采用此方法处理。
void LauncherController::setCurrentFrameToWindowedFrame()
{
    setVisible(false);
    QTimer::singleShot(100, this, [this]() {
        setCurrentFrame("WindowedFrame");
        setVisible(true);
    });
}

QString LauncherController::userAvatarUrl() const
{
    const auto accountsService = QStringLiteral("org.deepin.dde.Accounts1");
    const auto accountsPath = QStringLiteral("/org/deepin/dde/Accounts1");

    QDBusMessage findUser = QDBusMessage::createMethodCall(
        accountsService, accountsPath, accountsService,
        QStringLiteral("FindUserById"));
    findUser << QString::number(getuid());
    const QDBusMessage findReply
        = QDBusConnection::systemBus().call(findUser, QDBus::Block, 2000);
    if (findReply.type() != QDBusMessage::ReplyMessage
        || findReply.arguments().isEmpty()) {
        return {};
    }
    const QString userPath = findReply.arguments().constFirst().toString();
    if (userPath.isEmpty()) {
        return {};
    }

    QDBusMessage getIcon = QDBusMessage::createMethodCall(
        accountsService, userPath,
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    getIcon << QStringLiteral("org.deepin.dde.Accounts1.User")
            << QStringLiteral("IconFile");
    const QDBusMessage iconReply
        = QDBusConnection::systemBus().call(getIcon, QDBus::Block, 2000);
    if (iconReply.type() != QDBusMessage::ReplyMessage
        || iconReply.arguments().isEmpty()) {
        return {};
    }
    const QString iconUri
        = iconReply.arguments().constFirst()
              .value<QDBusVariant>()
              .variant()
              .toString()
              .trimmed();
    if (iconUri.isEmpty()) {
        return {};
    }

    const QUrl url(iconUri);
    if (url.isLocalFile()) {
        return QFileInfo::exists(url.toLocalFile()) ? url.toString() : QString();
    }
    if (QFileInfo::exists(iconUri)) {
        return QUrl::fromLocalFile(iconUri).toString();
    }
    return {};
}

QString LauncherController::userName() const
{
    const auto accountsService = QStringLiteral("org.deepin.dde.Accounts1");
    const auto accountsPath = QStringLiteral("/org/deepin/dde/Accounts1");

    QDBusMessage findUser = QDBusMessage::createMethodCall(
        accountsService, accountsPath, accountsService,
        QStringLiteral("FindUserById"));
    findUser << QString::number(getuid());
    const QDBusMessage findReply
        = QDBusConnection::systemBus().call(findUser, QDBus::Block, 2000);
    if (findReply.type() == QDBusMessage::ReplyMessage
        && !findReply.arguments().isEmpty()) {
        const QString userPath = findReply.arguments().constFirst().toString();
        if (!userPath.isEmpty()) {
            for (const QString &property : { QStringLiteral("FullName"),
                                             QStringLiteral("UserName") }) {
                QDBusMessage getProperty = QDBusMessage::createMethodCall(
                    accountsService, userPath,
                    QStringLiteral("org.freedesktop.DBus.Properties"),
                    QStringLiteral("Get"));
                getProperty << QStringLiteral("org.deepin.dde.Accounts1.User")
                            << property;
                const QDBusMessage propertyReply
                    = QDBusConnection::systemBus().call(getProperty,
                                                        QDBus::Block, 2000);
                if (propertyReply.type() != QDBusMessage::ReplyMessage
                    || propertyReply.arguments().isEmpty()) {
                    continue;
                }
                const QString value
                    = propertyReply.arguments().constFirst()
                          .value<QDBusVariant>()
                          .variant()
                          .toString()
                          .trimmed();
                if (!value.isEmpty()) {
                    return value;
                }
            }
        }
    }

    const QString envUser = qEnvironmentVariable("USER").trimmed();
    if (!envUser.isEmpty()) {
        return envUser;
    }
    return qEnvironmentVariable("LOGNAME").trimmed();
}

void LauncherController::openAccountSettings()
{
    setVisible(false);

    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.deepin.dde.ControlCenter1"),
        QStringLiteral("/org/deepin/dde/ControlCenter1"),
        QStringLiteral("org.deepin.dde.ControlCenter1"),
        QStringLiteral("ShowPage"));
    message << QStringLiteral("accounts");
    QDBusConnection::sessionBus().asyncCall(message);
}

void LauncherController::openLauncherSettings()
{
    setVisible(false);

    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.deepin.dde.ControlCenter1"),
        QStringLiteral("/org/deepin/dde/ControlCenter1"),
        QStringLiteral("org.deepin.dde.ControlCenter1"),
        QStringLiteral("ShowPage"));
    message << QStringLiteral("launcher");
    QDBusConnection::sessionBus().asyncCall(message);
}
