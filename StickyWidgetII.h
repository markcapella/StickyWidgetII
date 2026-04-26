
#pragma once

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
 * transparency), and has a transparent visual
 * background.
 *
 * While "Stuck" to the desktop, the widgets window
 * button in the panels Task manager is removed.
 *
 */

/**
 * Common charsets to enable colorized cout messages.
 * "Ansii escape sequences for cursor color controls".
 */
#define XCOLOR_NORMAL  "\033[0m"

#define XCOLOR_BLACK   "\033[0;30m"
#define XCOLOR_WHITE   "\033[0;37m"

#define XCOLOR_RED     "\033[0;31m"
#define XCOLOR_GREEN   "\033[1;32m"
#define XCOLOR_YELLOW  "\033[1;33m"
#define XCOLOR_BLUE    "\033[1;34m"
#define XCOLOR_MAGENTA "\033[1;35m"
#define XCOLOR_CYAN    "\033[1;36m"


// App globals.
extern SettingsHelper* mSettingsHelper;
extern Display* mDisplay;
extern XHelper* mXHelper;

extern PngHelper* mIconWrapper;

extern XVisualInfo mVisualInfoStruct;
extern Colormap mColormap;

extern StickyWindow* mStickyWindow;
