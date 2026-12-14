#include "TrayManager.h"
#include "services/Chime.h"
#include "services/SleepInhibitor.h"
#include "ui/countdown/CountdownSetupDialog.h"
#include "ui/floating/FloatingDisplayManager.h"
#include <QMenu>
#include <QAction>
#include <QSignalBlocker>

TrayManager::TrayManager(FloatingDisplayManager &displays, QObject *parent) : QObject(parent) {
    m_trayIcon = new QSystemTrayIcon(QIcon(":/icons/TrayIcon.svg"), this);
    m_trayIcon->setToolTip("ScreenBoard");
    m_sleepInhibitor = std::make_unique<SleepInhibitor>();

    m_menu = new QMenu();

    QAction *newCaptureAct = m_menu->addAction("New Capture");
    m_resumeLastCaptureAction = m_menu->addAction("Resume Last Capture");
    m_resumeLastCaptureAction->setEnabled(false);
    m_menu->addSeparator();
    addClockActions(displays);
    m_menu->addSeparator();
    m_keepAwakeAction = m_menu->addAction("Keep the computer awake");
    m_keepAwakeAction->setCheckable(true);
    QAction *quitAct = m_menu->addAction("Quit!");

    connect(m_keepAwakeAction, &QAction::toggled, this, [this](bool enabled) {
        if (m_sleepInhibitor->setEnabled(enabled)) return;

        const QSignalBlocker blocker(m_keepAwakeAction);
        m_keepAwakeAction->setChecked(m_sleepInhibitor->isEnabled());
        m_trayIcon->showMessage("ScreenBoard", "Unable to change the keep-awake setting.", QSystemTrayIcon::Warning);
    });
    connect(newCaptureAct, &QAction::triggered, this, &TrayManager::newCaptureRequested);
    connect(m_resumeLastCaptureAction, &QAction::triggered, this, &TrayManager::resumeLastCaptureRequested);
    connect(quitAct, &QAction::triggered, this, &TrayManager::quitRequested);

    m_trayIcon->setContextMenu(m_menu);
    m_trayIcon->show();
}

void TrayManager::addClockActions(FloatingDisplayManager &displays) {
    m_menu->addAction(tr("Clocks"))->setEnabled(false);

    auto *showTime = m_menu->addAction(tr("Show current time"));
    connect(showTime, &QAction::triggered, this, [&displays, showTime] {
        if (displays.isClockVisible()) {
            displays.hideClock();
            showTime->setText(tr("Show current time"));
        } else {
            displays.showClock();
            showTime->setText(tr("Hide current time"));
        }
    });

    auto *toggleUtc = m_menu->addAction(displays.isUTCVisible() ? tr("Hide UTC") : tr("Show UTC"));
    connect(toggleUtc, &QAction::triggered, &displays, &FloatingDisplayManager::toggleUTC);
    connect(&displays, &FloatingDisplayManager::utcVisibilityChanged, this, [toggleUtc](bool visible) {
        toggleUtc->setText(visible ? tr("Hide UTC") : tr("Show UTC"));
    });

    auto *chime = new Chime(this);
    auto *toggleChime = m_menu->addAction(tr("Chime on"));
    connect(toggleChime, &QAction::triggered, this, [chime, toggleChime] {
        chime->setEnabled(!chime->isEnabled());
        toggleChime->setText(chime->isEnabled() ? tr("Chime off") : tr("Chime on"));
    });

    auto *countdown = displays.countdown();
    auto *setup = m_menu->addAction(tr("Set countdown"));
    auto *pause = m_menu->addAction(tr("Pause countdown"));
    auto *cancel = m_menu->addAction(tr("Cancel countdown"));
    auto *done = m_menu->addAction(tr("Dismiss countdown"));
    pause->setVisible(false);
    cancel->setVisible(false);
    done->setVisible(false);

    connect(setup, &QAction::triggered, this, [countdown, setup] {
        setup->setEnabled(false);
        CountdownSetupDialog dialog;
        if (dialog.exec() == QDialog::Accepted) { countdown->startCountdown(dialog.durationSeconds(), dialog.countdownLabel()); }
        setup->setEnabled(true);
    });
    connect(pause, &QAction::triggered, this, [countdown] {
        if (countdown->state() == CountdownTimer::State::Running) {
            countdown->pauseCountdown();
        } else {
            countdown->continueCountdown();
        }
    });
    connect(cancel, &QAction::triggered, countdown, &CountdownTimer::cancelCountdown);
    connect(done, &QAction::triggered, countdown, &CountdownTimer::dismissFinishedCountdown);
    connect(countdown, &CountdownTimer::stateChanged, this,
            [setup, pause, cancel, done](CountdownTimer::State state) {
        const bool paused = state == CountdownTimer::State::Paused;
        const bool active = state == CountdownTimer::State::Running || paused;
        setup->setVisible(state == CountdownTimer::State::Idle);
        pause->setVisible(active);
        pause->setText(paused ? tr("Resume countdown") : tr("Pause countdown"));
        cancel->setVisible(active);
        done->setVisible(state == CountdownTimer::State::Finished);
    });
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