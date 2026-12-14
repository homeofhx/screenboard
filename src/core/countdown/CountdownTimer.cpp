#include "CountdownTimer.h"
#include <QDateTime>
#include <limits>

namespace {
constexpr int kUpdateIntervalMs = 100;
constexpr int kFlashIntervalMs = 500;
}

CountdownTimer::CountdownTimer(QObject *parent) : QObject(parent) {
    updateTimer.setInterval(kUpdateIntervalMs);
    connect(&updateTimer, &QTimer::timeout, this, &CountdownTimer::updateRemainingTime);

    flashTimer.setInterval(kFlashIntervalMs);
    connect(&flashTimer, &QTimer::timeout, this, &CountdownTimer::toggleFlash);

    updateDisplay();
}

void CountdownTimer::startCountdown(qint64 durationSeconds, const QString &label) {
    if (durationSeconds <= 0 || durationSeconds > std::numeric_limits<qint64>::max() / 1000) return;

    countdownLabel = label;
    remainingMs = durationSeconds * 1000;
    startedWithMs = remainingMs;
    startedAtMs = QDateTime::currentMSecsSinceEpoch();
    flashTimer.stop();
    setDisplayBrightness(true);
    updateDisplay();
    setState(State::Running);
    updateTimer.start();
    emit displayVisibilityChanged(true);
}

void CountdownTimer::pauseCountdown() {
    updateRemainingTime();
    if (currentState != State::Running) return;

    updateTimer.stop();
    setState(State::Paused);
}

void CountdownTimer::continueCountdown() {
    if (currentState != State::Paused) return;

    startedWithMs = remainingMs;
    startedAtMs = QDateTime::currentMSecsSinceEpoch();
    setState(State::Running);
    updateTimer.start();
}

void CountdownTimer::cancelCountdown() {
    if (currentState == State::Idle) return;

    updateTimer.stop();
    flashTimer.stop();
    remainingMs = 0;
    countdownLabel.clear();
    setDisplayBrightness(true);
    updateDisplay();
    setState(State::Idle);
    emit displayVisibilityChanged(false);
}

void CountdownTimer::dismissFinishedCountdown() {
    if (currentState == State::Finished) cancelCountdown();
}

void CountdownTimer::updateRemainingTime() {
    if (currentState != State::Running) return;

    const qint64 elapsedMs = qMax<qint64>(0, QDateTime::currentMSecsSinceEpoch() - startedAtMs);
    remainingMs = qMax<qint64>(0, startedWithMs - elapsedMs);
    updateDisplay();
    if (remainingMs == 0) finishCountdown();
}

void CountdownTimer::toggleFlash() {
    setDisplayBrightness(!displayIsBright);
}

void CountdownTimer::finishCountdown() {
    updateTimer.stop();
    remainingMs = 0;
    updateDisplay();
    setState(State::Finished);
    setDisplayBrightness(true);
    flashTimer.start();
}

void CountdownTimer::setState(State state) {
    if (currentState == state) return;
    currentState = state;
    emit stateChanged(currentState);
}

void CountdownTimer::updateDisplay() {
    const qint64 totalSeconds = remainingMs / 1000 + (remainingMs % 1000 != 0);
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;

    const QString newTime = QStringLiteral("-%1:%2:%3")
                                .arg(hours, 2, 10, QLatin1Char('0'))
                                .arg(minutes, 2, 10, QLatin1Char('0'))
                                .arg(seconds, 2, 10, QLatin1Char('0'));
    if (newTime == formattedTime && countdownLabel == displayedLabel) return;

    formattedTime = newTime;
    displayedLabel = countdownLabel;
    emit displayChanged(formattedTime, countdownLabel);
}

void CountdownTimer::setDisplayBrightness(bool bright) {
    if (displayIsBright == bright) return;
    displayIsBright = bright;
    emit displayBrightnessChanged(displayIsBright);
}