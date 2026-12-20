// SPDX-FileCopyrightText: 2023 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QtQml/qqml.h>
#include <QCommandLineOption>
#include <QFont>
#include <QObject>

class QTimer;
class Launcher1Adaptor;

namespace Dtk::Core {
class DConfig;
}

class LauncherController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool visible READ visible WRITE setVisible NOTIFY visibleChanged)
    Q_PROPERTY(QString currentFrame READ currentFrame WRITE setCurrentFrame NOTIFY currentFrameChanged)
    Q_PROPERTY(QString currentScreen READ currentScreen WRITE setCurrentScreen NOTIFY currentScreenChanged)
    Q_PROPERTY(bool fullscreenVerticalScroll READ fullscreenVerticalScroll WRITE setFullscreenVerticalScroll NOTIFY fullscreenVerticalScrollChanged)
    Q_PROPERTY(int fullscreenSortMode READ fullscreenSortMode WRITE setFullscreenSortMode NOTIFY fullscreenSortModeChanged)

    QML_NAMED_ELEMENT(LauncherController)
    QML_SINGLETON
    // I really don't want to expose those dbus API as public function...
    friend class Launcher1Adaptor;

public:

    static LauncherController &instance()
    {
        static LauncherController _instance;
        return _instance;
    }

    static LauncherController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
    {
        Q_UNUSED(qmlEngine)
        Q_UNUSED(jsEngine)
        return &instance();
    }

    ~LauncherController();

    bool visible() const;
    void setVisible(bool visible);
    bool isFullScreenFrame() const;
    QString currentFrame() const;
    void setCurrentFrame(const QString & frame);
    QString currentScreen() const;
    void setCurrentScreen(const QString & screen);
    bool fullscreenVerticalScroll() const;
    void setFullscreenVerticalScroll(bool vertical);
    int fullscreenSortMode() const;
    void setFullscreenSortMode(int mode);

    Q_INVOKABLE void hideWithTimer();
    Q_INVOKABLE void setAvoidHide(bool avoidHide);
    Q_INVOKABLE void cancelHide();
    Q_INVOKABLE QFont adjustFontWeight(const QFont& f, QFont::Weight weight);

    Q_INVOKABLE void closeAllPopups();
    Q_INVOKABLE void showHelp();
    Q_INVOKABLE void setCurrentFrameToWindowedFrame();
    Q_INVOKABLE QString userAvatarUrl() const;
    Q_INVOKABLE QString userName() const;
    Q_INVOKABLE void openAccountSettings();
    Q_INVOKABLE void openLauncherSettings();

signals:
    void currentFrameChanged();
    void currentScreenChanged();
    void visibleChanged(bool visible);
    void fullscreenVerticalScrollChanged();
    void fullscreenSortModeChanged();

public:
    QCommandLineOption optShow;
    QCommandLineOption optToggle;

    // called by dbus adapter
private:
    Q_PROPERTY(bool Visible READ visible NOTIFY VisibleChanged)
    void Exit();
    void Hide();
    void Show();
    void ShowByMode(qlonglong in0);
    void Toggle();
signals:
    void Closed();
    void Shown();
    void VisibleChanged(bool visible);

private:
    explicit LauncherController(QObject *parent=nullptr);

    QTimer *m_timer;
    Launcher1Adaptor * m_launcher1Adaptor;
    bool m_visible;
    bool m_showPending = false;
    QString m_currentFrame;
    QString m_currentScreen;
    bool m_pendingHide = false;
    bool m_avoidHide = true;
    bool m_fullscreenVerticalScroll = false;
    int m_fullscreenSortMode = 0;
    Dtk::Core::DConfig *m_launchpadConfig = nullptr;
};
