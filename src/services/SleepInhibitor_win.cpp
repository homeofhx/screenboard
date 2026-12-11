#include "SleepInhibitor.h"
#include <windows.h>

class SleepInhibitor::Impl {
public:
    bool enabled = false;
};

SleepInhibitor::SleepInhibitor() : m_impl(std::make_unique<Impl>()) {}

SleepInhibitor::~SleepInhibitor() {
    setEnabled(false);
}

bool SleepInhibitor::setEnabled(bool enabled) {
    if (enabled == isEnabled()) return true;

    const EXECUTION_STATE state = enabled
        ? ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED
        : ES_CONTINUOUS;
    if (!SetThreadExecutionState(state)) return false;

    m_impl->enabled = enabled;
    return true;
}

bool SleepInhibitor::isEnabled() const {
    return m_impl->enabled;
}