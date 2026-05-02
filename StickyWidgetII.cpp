
#include "Global.h"

/**
 * StickyWidgetII is an X-based prototype for windows that
 * act like KDE Plasmoids.
 *
 * Desktop widgets with various views can be stuck in
 * place to the desktop below other windows.
 *
 * Widget remembers position, size, settings etc.
 *
 * Cursor hover reveals SettingsButton that toggles widget
 * in & out of "Stuck" state.
 *
 * When stuck to the desktop, widget ignores clicks &
 * passes all mouse actions to desktop (input
 * transparency), and has a transparent visual background.
 *
 * While "Stuck" to the desktop, the widgets window
 * button in the panels Task manager is removed.
 *
 */
SettingsHelper* mSettingsHelper = nullptr;
Display* mDisplay = nullptr;
XHelper* mXHelper = nullptr;
PngHelper* mIconWrapper = nullptr;

XVisualInfo mVisualInfoStruct{};
Colormap mColormap{};

StickyWindow* mStickyWindow = nullptr;


/**
 * Main.
 */
int main(int argc, char** argv) {
    // Some Qt6 setup.
    QCoreApplication::setOrganizationName(ORG_NAME);
    QCoreApplication::setApplicationName(APP_NAME);
    QCoreApplication app(argc, argv);

    // Init Settings helper global.
    mSettingsHelper = new SettingsHelper(APP_NAME);

    // Init mDisplay global.
    mDisplay = (new DisplayHelper())->getDisplay();
    if (mDisplay == nullptr) {
        cout << endl << XCOLOR_RED << "StickyWidgetII: X11 "
            "Windows are unavailable with this Desktop - "
            "FATAL." << XCOLOR_NORMAL << endl;
        return true;
    }

    // Set X Error handler (quiets non-errors).
    mXHelper = new XHelper();
    XSetErrorHandler(mXHelper->handleX11ErrorEvent);

    // Get wrapped PNG file for the Icon.
    mIconWrapper = new PngHelper({
        string("/usr/local/") + ICON_INSTALL_LOCATION +
            string("/") + APP_NAME + string(".png"),
        string("../") + APP_NAME + string(".png")
    });
    if (mIconWrapper->hasErrorStatus()) {
        cout << endl << XCOLOR_RED << "StickyWidgetII: " <<
            mIconWrapper->errorStatus() <<
            XCOLOR_NORMAL << endl;
        return true;
    }

    // Ensure we have a compositor running.
    if (!mXHelper->isACompositorRunning()) {
        cout << endl << XCOLOR_RED << "StickyWidgetII: A "
            "Compositor isn't running, widgets lose "
            "transparency - FATAL." << XCOLOR_NORMAL << endl;
        return true;
    }

    // Ensure the compositor has true, per-pixel, alpha
    // blended transparency.
    const int VISUAL_COLOR_DEPTH = 32;
    if (XMatchVisualInfo(mDisplay, DefaultScreen(mDisplay),
        VISUAL_COLOR_DEPTH, TrueColor, &mVisualInfoStruct)) {
        mColormap = XCreateColormap(mDisplay,
            RootWindow(mDisplay, DefaultScreen(mDisplay)),
            mVisualInfoStruct.visual, AllocNone);
    } else {
        cout << endl << XCOLOR_RED << "StickyWidgetII: A "
            "Compositor is running, but is incapable of "
            "transparency - FATAL." << XCOLOR_NORMAL << endl;
        return true;
    }

    // Create window (shown), & run until done.
    StickyWindow* mStickyWindow = new StickyWindow();
    if (mStickyWindow->getX11Window() != None) {
        mStickyWindow->run();
        delete mStickyWindow;
    }

    XCloseDisplay(mDisplay);
    return false;
}
