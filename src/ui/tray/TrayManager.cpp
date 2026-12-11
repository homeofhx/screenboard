#include "TrayManager.h"
#include "services/SleepInhibitor.h"
#include <QMenu>
#include <QAction>
#include <QSignalBlocker>

TrayManager::TrayManager(QObject *parent) : QObject(parent) {
    m_trayIcon = new QSystemTrayIcon(QIcon(":/icons/TrayIcon.svg"), this);
    m_trayIcon->setToolTip("ScreenBoard");
    m_sleepInhibitor = std::make_unique<SleepInhibitor>();

    m_menu = new QMenu();

    m_keepAwakeAction = m_menu->addAction("Keep the computer awake");
    m_keepAwakeAction->setCheckable(true);
    m_menu->addSeparator();
    QAction *newCaptureAct = m_menu->addAction("New Capture");
    m_resumeLastCaptureAction = m_menu->addAction("Resume Last Capture");
    QAction *quitAct = m_menu->addAction("Quit!");
    m_resumeLastCaptureAction->setEnabled(false);

    connect(m_keepAwakeAction, &QAction::toggled, this, [this](bool enabled) {
        if (m_sleepInhibitor->setEnabled(enabled)) return;

        const QSignalBlocker blocker(m_keepAwakeAction);
        m_keepAwakeAction->setChecked(m_sleepInhibitor->isEnabled());
        m_trayIcon->showMessage("ScreenBoard", "Unable to change the keep-awake setting.",
                                QSystemTrayIcon::Warning);
    });
    connect(newCaptureAct, &QAction::triggered, this, &TrayManager::newCaptureRequested);
    connect(m_resumeLastCaptureAction, &QAction::triggered, this, &TrayManager::resumeLastCaptureRequested);
    connect(quitAct, &QAction::triggered, this, &TrayManager::quitRequested);

    m_trayIcon->setContextMenu(m_menu);
    m_trayIcon->show();
}

void TrayManager::setResumeLastCaptureEnabled(bool enabled) {
    m_resumeLastCaptureAction->setEnabled(enabled);
}

bool TrayManager::isResumeLastCaptureEnabled() const {
    return m_resumeLastCaptureAction->isEnabled();
}

TrayManager::~TrayManager() {
    m_trayIcon->setContextMenu(nullptr);
    delete m_menu;
}