// SPDX-FileCopyrightText: 2026 Eike Hein <hein@kde.org>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

#pragma once

#include "settings/LaunchSettings.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>
#include <memory>

class QQuickWindow;
class QQuickItem;
class QQmlApplicationEngine;

Q_MOC_INCLUDE("TabModel.h")
Q_MOC_INCLUDE("TerminalTab.h")
Q_MOC_INCLUDE("TerminalSession.h")
Q_MOC_INCLUDE("PaneNode.h")
Q_MOC_INCLUDE(<QQuickItem>)

namespace Kwi
{
class TerminalSettings;
class TerminalPresets;
class TerminalPaletteModel;
class TabModel;
class TerminalSession;
class TerminalTab;
class PaneNode;

struct LaunchOptions {
    LaunchRequest launch;
    QString presetName{};
    QString title{};
    bool hold{false};
    bool newTab{false};
    bool fullscreen{false};
};

class WindowManager final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Window managers are provided by the application.")
    Q_PROPERTY(Kwi::TerminalTab *draggedTab READ draggedTab NOTIFY draggedTabChanged)

public:
    WindowManager(TerminalSettings *settings, TerminalPresets *presets, TerminalPaletteModel *palettes, QObject *parent = nullptr);
    ~WindowManager() override;

    QQuickWindow *launch(const LaunchOptions &options);
    [[nodiscard]] int count() const;
    [[nodiscard]] TabModel *sessions(const QQuickWindow *window) const;
    [[nodiscard]] Q_INVOKABLE QQuickItem *paneContent(Kwi::PaneNode *pane);
    Q_INVOKABLE void detachPane(Kwi::TabModel *source, Kwi::TerminalSession *session);

    [[nodiscard]] TerminalTab *draggedTab() const;
    [[nodiscard]] Q_INVOKABLE QString beginTabDrag(Kwi::TabModel *source, Kwi::TerminalTab *tab);
    [[nodiscard]] Q_INVOKABLE bool acceptsTabDrag(const QString &token) const;
    Q_INVOKABLE bool dropTab(const QString &token, Kwi::TabModel *destination, int insertionIndex);
    Q_INVOKABLE void finishTabDrag(const QString &token, int action);

Q_SIGNALS:
    void draggedTabChanged();

private:
    class WindowContext;
    [[nodiscard]] WindowContext *createWindow();
    void initializeWindow(WindowContext *context);
    [[nodiscard]] WindowContext *contextForSessions(const TabModel *sessionModel) const;
    void activate(WindowContext *context, bool fullscreen = false);
    void setActiveWindow(QQuickWindow *window);
    void detach(WindowContext *source, TerminalTab *tab);
    void completeTabDrop(const QString &token);
    void clearTabDrag();
    void disposeWindow(WindowContext *context);
    void updateProgress();
    void requestQuit(WindowContext *context, bool force);
    void cancelQuit(const TabModel *source);
    [[nodiscard]] QList<QPointer<TerminalSession>> sessionSnapshot() const;

    TerminalSettings *m_settings;
    TerminalPresets *m_presets;
    TerminalPaletteModel *m_palettes;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    QHash<PaneNode *, QQuickItem *> m_paneContents{};
    QList<WindowContext *> m_windows{};
    QPointer<QQuickWindow> m_activeWindow{};
    QVariantMap m_lastProgress{};

    QString m_dragToken{};
    QPointer<TabModel> m_dragSource{};
    QPointer<TerminalTab> m_draggedTab{};
    QPointer<TabModel> m_dropDestination{};
    QPointer<TerminalTab> m_dropBeforeTab{};
    bool m_dropAtEnd{false};
    bool m_dropRecorded{false};
    bool m_dragFinishing{false};

    quint64 m_quitRequestSerial{0};
    QPointer<TabModel> m_quitRequester{};
};
}
