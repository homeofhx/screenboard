SOURCES += \
    $$SCREENBOARD_ROOT/src/services/ImageExporter.cpp \
    $$SCREENBOARD_ROOT/src/services/ScreenshotManager.cpp

HEADERS += \
    $$SCREENBOARD_ROOT/src/services/ImageExporter.h \
    $$SCREENBOARD_ROOT/src/services/SleepInhibitor.h \
    $$SCREENBOARD_ROOT/src/services/ScreenshotManager.h

macx {
    OBJECTIVE_SOURCES += $$SCREENBOARD_ROOT/src/services/SleepInhibitor_mac.mm
}

win32 {
    SOURCES += $$SCREENBOARD_ROOT/src/services/SleepInhibitor_win.cpp
}

unix:!macx {
    QT += dbus
    SOURCES += $$SCREENBOARD_ROOT/src/services/SleepInhibitor_unix.cpp
}