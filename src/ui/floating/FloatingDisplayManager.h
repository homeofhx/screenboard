#ifndef FLOATINGDISPLAYMANAGER_H
#define FLOATINGDISPLAYMANAGER_H
#include "core/countdown/CountdownTimer.h"
#include <QObject>
#include <QTimer>
#include <memory>
#include <vector>

class FloatingDisplayWindow;
class QScreen;

class FloatingDisplayManager : public QObject {
    Q_OBJECT

public:
    explicit FloatingDisplayManager(QObject *parent = nullptr);
    ~FloatingDisplayManager() override;

    bool isUTCVisible() const { return utcVisible; }
    bool isClockVisible() const { return clockVisible; }
    CountdownTimer *countdown() { return &countdownTimer; }
    void setSuppressed(bool suppressed);

public slots:
    void toggleUTC();
    void showClock();
    void hideClock();

signals:
    void utcVisibilityChanged(bool visible);

private:
    void addScreen(QScreen *screen);
    void removeScreen(QScreen *screen);
    void updateTime();
    void updateWindowVisibility();

    bool utcVisible = true;
    bool clockVisible = false;
    bool displaysSuppressed = false;
    CountdownTimer countdownTimer;
    QTimer clockUpdateTimer;
    std::vector<std::unique_ptr<FloatingDisplayWindow>> displays;
};

#endif