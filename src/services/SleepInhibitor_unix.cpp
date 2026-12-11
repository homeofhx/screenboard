#include "SleepInhibitor.h"
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusUnixFileDescriptor>

class SleepInhibitor::Impl {
public:
    QDBusUnixFileDescriptor sleepDescriptor;
    uint screenSaverCookie = 0;
    bool screenSaverInhibited = false;
};

namespace {
QDBusInterface makeScreenSaverInterface() {
    return {QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"),
            QStringLiteral("org.freedesktop.ScreenSaver"), QDBusConnection::sessionBus()};
}
}

SleepInhibitor::SleepInhibitor() : m_impl(std::make_unique<Impl>()) {}

SleepInhibitor::~SleepInhibitor() {
    setEnabled(false);
}

bool SleepInhibitor::setEnabled(bool enabled) {
    if (enabled && isEnabled()) return true;
    if (!enabled && !m_impl->sleepDescriptor.isValid() && !m_impl->screenSaverInhibited) return true;

    if (enabled) {
        QDBusInterface login(QStringLiteral("org.freedesktop.login1"),
                             QStringLiteral("/org/freedesktop/login1"),
                             QStringLiteral("org.freedesktop.login1.Manager"),
                             QDBusConnection::systemBus());
        const QDBusReply<QDBusUnixFileDescriptor> sleepReply = login.call(
            QStringLiteral("Inhibit"), QStringLiteral("sleep:idle"), QStringLiteral("ScreenBoard"),
            QStringLiteral("Keep the computer awake"), QStringLiteral("block"));
        if (sleepReply.isValid()) m_impl->sleepDescriptor = sleepReply.value();

        QDBusInterface saver = makeScreenSaverInterface();
        const QDBusReply<uint> saverReply = saver.call(QStringLiteral("Inhibit"), QStringLiteral("ScreenBoard"),
                                                        QStringLiteral("Keep the computer awake"));
        if (saverReply.isValid()) {
            m_impl->screenSaverCookie = saverReply.value();
            m_impl->screenSaverInhibited = true;
        }

        if (m_impl->sleepDescriptor.isValid() && m_impl->screenSaverInhibited) return true;

        setEnabled(false);
        return false;
    }

    if (m_impl->screenSaverInhibited) {
        QDBusInterface saver = makeScreenSaverInterface();
        saver.call(QStringLiteral("UnInhibit"), m_impl->screenSaverCookie);
        m_impl->screenSaverCookie = 0;
        m_impl->screenSaverInhibited = false;
    }
    m_impl->sleepDescriptor = QDBusUnixFileDescriptor();
    return true;
}

bool SleepInhibitor::isEnabled() const {
    return m_impl->sleepDescriptor.isValid() && m_impl->screenSaverInhibited;
}