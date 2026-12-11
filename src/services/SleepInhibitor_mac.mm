#include "SleepInhibitor.h"
#import <Foundation/Foundation.h>

class SleepInhibitor::Impl {
public:
    id<NSObject> activity = nil;
};

SleepInhibitor::SleepInhibitor() : m_impl(std::make_unique<Impl>()) {}

SleepInhibitor::~SleepInhibitor() {
    setEnabled(false);
}

bool SleepInhibitor::setEnabled(bool enabled) {
    if (enabled == isEnabled()) return true;

    @autoreleasepool {
        if (enabled) {
            const NSActivityOptions options = NSActivityIdleSystemSleepDisabled | NSActivityIdleDisplaySleepDisabled;
            id<NSObject> activity = [NSProcessInfo.processInfo beginActivityWithOptions:options
                                                                                reason:@"Keep the computer awake"];
            if (!activity) return false;
            m_impl->activity = [activity retain];
        } else {
            [NSProcessInfo.processInfo endActivity:m_impl->activity];
            [m_impl->activity release];
            m_impl->activity = nil;
        }
    }

    return true;
}

bool SleepInhibitor::isEnabled() const {
    return m_impl->activity != nil;
}