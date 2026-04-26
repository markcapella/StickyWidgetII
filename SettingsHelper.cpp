
#include "Global.h"

/**
 * SettingsHelper provides a permanant keyed values
 * store for user preferences in a file tied to appName.
 *
 */
SettingsHelper::SettingsHelper(const QString appName) {

    mSettingsApp = appName;
}

/**
 * Getters for window minimum Width & Height.
 */
double
SettingsHelper::getWindowMinimumWidth() {
    return getQSettings()->value("minimumWindowWidth", 48).
        toDouble();
}
double
SettingsHelper::getWindowMinimumHeight() {
    return getQSettings()->value("minimumWindowHeight", 48).
        toDouble();
}

/**
 * Setters for window minimum Width & Height.
 */
void
SettingsHelper::setWindowMinimumWidth(const double w) {
    return getQSettings()->setValue("minimumWindowWidth", w);
}
void
SettingsHelper::setWindowMinimumHeight(const double h) {
    return getQSettings()->setValue("minimumWindowHeight", h);
}

/**
 * Getter & setters for canvas offset x & y in window.
 */
double
SettingsHelper::getCanvasXPos() {
    return getQSettings()->value("canvasXPos", 0).toDouble();
}
double
SettingsHelper::getCanvasYPos() {
    return getQSettings()->value("canvasYPos", 0).toDouble();
}

void
SettingsHelper::setCanvasXPos(const double pos) {
    getQSettings()->setValue("canvasXPos", pos);
}
void
SettingsHelper::setCanvasYPos(const double pos) {
    getQSettings()->setValue("canvasYPos", pos);
}

/**
 * Getters for window workspace, x / y, width / height.
 */
long
SettingsHelper::getWindowWorkspace() {
    return getQSettings()->value("windowWorkspace", -1).toInt();
}
double
SettingsHelper::getWindowXPos() {
    return getQSettings()->value("windowXPos", -1).toDouble();
}
double
SettingsHelper::getWindowYPos() {
    return getQSettings()->value("windowYPos", -1).toDouble();
}
double
SettingsHelper::getWindowWidth() {
    return getQSettings()->value("windowWidth", 300).toDouble();
}
double
SettingsHelper::getWindowHeight() {
    return getQSettings()->value("windowHeight", 125).toDouble();
}

/**
 * Setters for window workspace, x / y, width / height.
 */
void
SettingsHelper::setWindowWorkspace(const long workspace) {
    getQSettings()->setValue("windowWorkspace", (int) workspace);
}
void
SettingsHelper::setWindowXPos(const int xPos) {
    if (xPos != getWindowXPos()) {
        getQSettings()->setValue("windowXPos", xPos);
    }
}
void
SettingsHelper::setWindowYPos(const int yPos) {
    if (yPos != getWindowYPos()) {
        getQSettings()->setValue("windowYPos", yPos);
    }
}
void
SettingsHelper::setWindowWidth(const int width) {
    if (width != getWindowWidth()) {
        getQSettings()->setValue("windowWidth", width);
    }
}
void
SettingsHelper::setWindowHeight(const int height) {
    if (height != getWindowHeight()) {
        getQSettings()->setValue("windowHeight", height);
    }
}

/**
 * Getters & setters of window border & title
 * visibility state & attributes.
 */
bool
SettingsHelper::isWindowPinned() {
    return getQSettings()->value("windowPinned", true).toBool();
}
void
SettingsHelper::setWindowPinned(const bool pinState) {
    getQSettings()->setValue("windowPinned", pinState);
}

/**
 * Helper to return a new QSettings object for pref
 * access based on our appName.
 */
QSettings*
SettingsHelper::getQSettings() {
    return new QSettings(getQSettingsFile(), QSettings::IniFormat);
}

/**
 * Helper to return a QSettings filename from appName.
 */
QString
SettingsHelper::getQSettingsFile() {
    return getenv("HOME") + QStringLiteral("/.local/") +
        mSettingsApp + ".ini";
}
