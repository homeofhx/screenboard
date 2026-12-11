#pragma once
#include <memory>

class SleepInhibitor {
public:
    SleepInhibitor();
    ~SleepInhibitor();

    bool setEnabled(bool enabled);
    bool isEnabled() const;

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};