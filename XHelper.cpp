
#include "Global.h"

/**
 * XHelper provides common X related methods.
 *
 */
XHelper::XHelper() {
    mAtomDMSupportsWMCheck = XInternAtom(mDisplay,
        "_NET_SUPPORTING_WM_CHECK", False);
    mAtomGetWMName = XInternAtom(mDisplay,
        "_NET_WM_NAME", False);
    mAtomGetUTF8String = XInternAtom(mDisplay,
        "UTF8_STRING", False);
 }

/**
 * This method traps and handles X11 errors.
 */
int
XHelper::handleX11ErrorEvent(Display* display,
    XErrorEvent* event) {
    if (event->error_code == BadWindow ||
        event->error_code == BadAccess ||
        event->error_code == BadMatch) {
        return 0;
    }

    // Print the error message of the event.
    const int MAX_MESSAGE_BUFFER_LENGTH = 4096;
    char msg[MAX_MESSAGE_BUFFER_LENGTH];
    XGetErrorText(display, event->error_code, msg,
        sizeof(msg));

    printf("%sStickyWidget: handleX11ErrorEvent() %s.%s\n",
        XCOLOR_RED, msg, XCOLOR_NORMAL);
    return 1;
}

/**
 * This method returns the Window Managers name.
 */
string
XHelper::getWindowManagerName() {
    if (!canDisplayReportWMName()) {
        return "";
    }

    const Window ROOT_WINDOW = getRootWindowFromDisplay();
    if (!ROOT_WINDOW) {
        return "";
    }

    const string WM_NAME = getWMNameFromRootWindow(
        ROOT_WINDOW);
    return WM_NAME == "GNOME Shell" ?
        "Gnome Shell (Mutter)" : WM_NAME;
}

/**
 * Helper method to check if the DM can report
 * information about the WM.
 */
bool
XHelper::canDisplayReportWMName() {
    return mAtomDMSupportsWMCheck && mAtomGetWMName &&
        mAtomGetUTF8String;
}

/**
 * Helper method to get the Root Window of the DM.
 */
Window
XHelper::getRootWindowFromDisplay() {
    Atom resultType;
    int resultFormat;
    unsigned long resultCount;
    unsigned long unused;

    unsigned char* resultWindowPtr = nullptr;
    if (XGetWindowProperty(mDisplay, DefaultRootWindow(mDisplay),
        mAtomDMSupportsWMCheck, 0, 1, False, XA_WINDOW,
        &resultType, &resultFormat, &resultCount,
        &unused, &resultWindowPtr) == Success) {

        if (resultWindowPtr != nullptr) {
            if (resultType == XA_WINDOW &&
                resultFormat == 32 && resultCount == 1) {
                const Window ROOT_WINDOW = *reinterpret_cast
                    <Window*> (resultWindowPtr);
                XFree(resultWindowPtr);
                resultWindowPtr = nullptr;
                return ROOT_WINDOW;
            }
            XFree(resultWindowPtr);
            resultWindowPtr = nullptr;
        }
    }

    return None;
}

/**
 * Helper method to get the WM Name from the
 * DM's Root Window.
 */
string
XHelper::getWMNameFromRootWindow(const Window rootWindow) {
    if (rootWindow == None) {
        return "";
    }

    Atom resultType;
    int resultFormat;
    unsigned long resultCount;
    unsigned long unused;

    unsigned char* resultWindowPtr = nullptr;
    if (XGetWindowProperty(mDisplay, rootWindow,
        mAtomGetWMName, 0, 1024, False, mAtomGetUTF8String,
        &resultType, &resultFormat, &resultCount,
        &unused, &resultWindowPtr) == Success) {

        if (resultWindowPtr != nullptr) {
            if (resultType == mAtomGetUTF8String ||
                resultType == XA_STRING) {
                const string WM_NAME(reinterpret_cast
                    <char*> (resultWindowPtr), resultCount);
                XFree(resultWindowPtr);
                resultWindowPtr = nullptr;
                return WM_NAME;
            }
        }
    }

    return "";
}

/**
 * This method determines if a compositor is running.
 */
bool
XHelper::isACompositorRunning() {
    return XGetSelectionOwner(mDisplay, XInternAtom(
        mDisplay, "_NET_WM_CM_S0", False)) != None;
}

/**
 * This method checks if the desktop is currently
 * being shown, (which hides all windows).
 */
bool
XHelper::isDesktopShowing() {
    Atom type; int format;
    unsigned long nItems, unusedBytes;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, DefaultRootWindow(
        mDisplay), XInternAtom(mDisplay,
        "_NET_SHOWING_DESKTOP", False), 0, (~0L), False,
        AnyPropertyType, &type, &format, &nItems,
        &unusedBytes, &properties) == Success &&
        format == 32 && nItems > 0 &&
        (*(long*) (void*) properties == 1)) {
        XFree(properties);
        return true;
    }
    XFree(properties);

    return false;
}

/**
 * This method returns the number of the current workspace,
 * where the OS allows multiple / virtual workspaces.
 * result == -1 is all windows are visible.
 */
long
XHelper::getVisibleWorkspace() {
    Atom type; int format;
    unsigned long nItems, unusedBytes;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, DefaultRootWindow(
        mDisplay), XInternAtom(mDisplay, "_NET_CURRENT_DESKTOP",
        False), 0, 1, False, AnyPropertyType, &type, &format,
        &nItems, &unusedBytes, &properties) == Success &&
        type == XA_CARDINAL) {
        const long result = *(long*) (void*) properties;
        XFree(properties);
        return result;
    }
    XFree(properties);
    properties = nullptr;

    // This is a legacy property used by older window managers,
    // particularly those following the older GNOME 1.x hints.
    // It is rarely used today.
    if (XGetWindowProperty(mDisplay, DefaultRootWindow(
        mDisplay), XInternAtom(mDisplay, "_WIN_WORKSPACE",
        False), 0, 1, False, AnyPropertyType, &type, &format,
        &nItems, &unusedBytes, &properties) == Success &&
        type == XA_CARDINAL) {
        const long result = *(long*) (void*) properties;
        XFree(properties);
        return result;
    }
    XFree(properties);

    return -1;
}

/**
 * Method returns a a list of active X11 windows
 * in stacking order.
 */
vector<Window>
XHelper::getWindowsStackedList() {
    Atom type; int format;
    unsigned long nItems, unusedBytes;
    unsigned char* properties = nullptr;

    vector<Window> result;
    if (XGetWindowProperty(mDisplay, DefaultRootWindow(mDisplay),
        XInternAtom(mDisplay, "_NET_CLIENT_LIST_STACKING", False),
        0L, 1024, False, XA_WINDOW, &type, &format, &nItems,
        &unusedBytes, &properties) == Success) {
        Window* windows = (Window*) properties;
        // 0 is desktop, add up.
        for (int i = 0; i < nItems; i++) {
            result.push_back(windows[i]);
        }
    }
    XFree(properties);

    return result;
}

/**
 * Method returns if a window is in the list
 * of active X11 windows.
 */
bool
XHelper::isWindowInStackedList(const Window window) {
    const vector<Window> windows = getWindowsStackedList();
    const int WINDOWS_SIZE = windows.size();

    // 0 is desktop, search order unimportant.
    for (int i = 0; i < WINDOWS_SIZE; i++) {
        if (windows[i] == window) {
            return true;
        }
    }
    return false;
}

/**
 * This method waits until a window is in the list
 * of active X11 windows.
 */
bool
XHelper::waitForWindowInStackedList(const Window window,
    const int maxWaitTimeMS) {
    if (isWindowInStackedList(window)) {
        return true;
    }

    const chrono::milliseconds MAX_WAIT_TIME(maxWaitTimeMS);
    const chrono::milliseconds DELAY_TIME(10);
    chrono::milliseconds timeWaited(0);

    while (timeWaited < MAX_WAIT_TIME) {
        if (isWindowInStackedList(window)) {
            return true;
        }
        this_thread::sleep_for(DELAY_TIME);
        timeWaited += DELAY_TIME;
    }
    return false;
}

/**
 * This method waits until a window is in the list of
 * active X11 windows and mapped or unmapped as requested.
 */
bool
XHelper::waitForWindowMapState(const Window window,
    const MapState mapState, const int maxWaitTimeMS) {
    const WinInfo* WININFO = getWinInfoForWindow(window);
    if (WININFO && WININFO->mapState == mapState) {
        return true;
    }

    const chrono::milliseconds MAX_WAIT_TIME(maxWaitTimeMS);
    const chrono::milliseconds DELAY_TIME(10);
    chrono::milliseconds timeWaited(0);

    while (timeWaited < MAX_WAIT_TIME) {
        const WinInfo* WININFO = getWinInfoForWindow(window);
        if (WININFO && WININFO->mapState == mapState) {
                return true;
        }
        this_thread::sleep_for(DELAY_TIME);
        timeWaited += DELAY_TIME;
    }
    return false;
}

/**
 * This method waits until a window is in the list of
 * active X11 windows and @ requested position.
 */
bool
XHelper::waitForWindowMove(const Window window,
    const QPoint position, const int maxWaitTimeMS) {
    const chrono::milliseconds MAX_WAIT_TIME(maxWaitTimeMS);
    const chrono::milliseconds DELAY_TIME(10);
    chrono::milliseconds timeWaited(0);

    // Wait allows move to same position.
    this_thread::sleep_for(DELAY_TIME);

    while (timeWaited < MAX_WAIT_TIME) {
        const WinInfo* WININFO = getWinInfoForWindow(window);
        if (WININFO &&
            WININFO->combinedCanvas.x() == position.x() &&
            WININFO->combinedCanvas.y() == position.y()) {
            return true;
        }
        this_thread::sleep_for(DELAY_TIME);
        timeWaited += DELAY_TIME;
    }
    return false;
}

/**
 * Getter to return WinInfo* for a Window.
 */
int
XHelper::getWindowStackNumber(const Window window) {
    const vector<WinInfo*> winInfos = getWinInfoList();
    const int WININFO_SIZE = winInfos.size();

    // 0 is desktop, search order unimportant.
    for (int i = 0; i < WININFO_SIZE; i++) {
        WinInfo* winInfo = winInfos[i];
        if (winInfo->window == window) {
            return i;
        }
    }
    return -1;
}

/**
 * Getter for Window size attributes.
 */
XWindowAttributes
XHelper::getWindowAttributes(const Window window) {
    XWindowAttributes wAttrs = { .x = -1, .y = -1,
        .width = -1, .height = -1, .map_state = -1 };
    XGetWindowAttributes(mDisplay, window, &wAttrs);

    return wAttrs;
}

/**
 * Sets window titlebar, border to desired visibility.
 */
void
XHelper::setWindowBorderState(const Window window,
    const bool state) {
    const Atom WINDOW_TYPE = XInternAtom(mDisplay,
        "_NET_WM_WINDOW_TYPE", false);
    const Atom TYPE_DESIRED = XInternAtom(mDisplay, state ?
        "_NET_WM_WINDOW_TYPE_NORMAL" :
        "_NET_WM_WINDOW_TYPE_SPLASH", false);

    XChangeProperty(mDisplay, window, WINDOW_TYPE, XA_ATOM, 32,
        PropModeReplace, (unsigned char*) &TYPE_DESIRED, 1);
}

/**
 * This method returns a 40-char window title string.
 *    Replace unprintables with SPACE.
 */
string
XHelper::getWindowTitle(const Window window) {
    const int TITLE_LENGTH = 40;
    char mTitleOfWindow[TITLE_LENGTH + 1] = "";

    XTextProperty titleBarName;
    int outP = 0;

    if (XGetWMName(mDisplay, window, &titleBarName)) {
        const char* NAME_PTR = (char*) titleBarName.value;
        const int NAME_LEN = strlen(NAME_PTR);

        for (; outP < NAME_LEN && outP < TITLE_LENGTH; outP++) {
            mTitleOfWindow[outP] = isprint(*(NAME_PTR + outP)) ?
                *(NAME_PTR + outP) : ' ';
        }
        XFree(titleBarName.value);
    }

    for (; outP < TITLE_LENGTH; outP++) {
        mTitleOfWindow[outP] = ' ';
    }
    mTitleOfWindow[outP] = '\0';

    return string(mTitleOfWindow);
}

/**
 * This method determines which workspace a
 * window is visible on. result == -1 means all.
 */
long
XHelper::getWindowWorkspace(const Window window) {
    Atom type; int format;
    unsigned long nItems, unusedBytes;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(
        mDisplay, "_NET_WM_DESKTOP", False), 0, 1, False,
        AnyPropertyType, &type, &format, &nItems,
        &unusedBytes, &properties) == Success &&
        type == XA_CARDINAL && properties) {
        const long result = *(long*) (void*) properties;
        XFree(properties);
        return result;
    }
    XFree(properties);
    properties = nullptr;

    // This is a legacy property used by older window managers,
    // particularly those following the older GNOME 1.x hints.
    // It is rarely used today.
    if (XGetWindowProperty(mDisplay, window, XInternAtom(
        mDisplay, "_WIN_WORKSPACE", False), 0, 1, False,
        AnyPropertyType, &type, &format, &nItems,
        &unusedBytes, &properties) == Success &&
        type == XA_CARDINAL && properties) {
        const long result = *(long*) (void*) properties;
        XFree(properties);
        return result;
    }
    XFree(properties);

    return -1;
}

/**
 * This method sets the workspace value for a window.
 */
void
XHelper::setWindowWorkspace(const Window window,
    const long workspace) {
    if (workspace == -1) {
        XChangeProperty(mDisplay, window, XInternAtom(mDisplay,
            "_NET_WM_DESKTOP", false), XA_ATOM, 32,
            PropModeReplace, NULL, 0);
        return;
    }

    XChangeProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_DESKTOP", false), XA_CARDINAL, 32,
        PropModeReplace, (unsigned char*) &workspace, 1);
    XFlush(mDisplay);
}

/**
 * This method checks if a window is hidden.
 */
bool
XHelper::isWindowHidden(const Window window) {
    if (isWindowHiddenByNetWMState(window)) {
        return true;
    }
    if (isWindowHiddenByWMState(window)) {
        return true;
    }
    if (isDesktopShowing()) {
        return true;
    }

    return false;
}

/**
 * This method checks "_NET_WM_STATE" for
 * window HIDDEN attribute.
 */
bool
XHelper::isWindowHiddenByNetWMState(const Window window) {
    Atom type; int format;
    unsigned long nItems, unusedBytes;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(
        mDisplay, "_NET_WM_STATE", False), 0, (~0L), False,
        AnyPropertyType, &type, &format, &nItems,
        &unusedBytes, &properties) == Success &&
        format == 32) {
        for (unsigned long i = 0; i < nItems; i++) {
            char* nameString = XGetAtomName(mDisplay,
                ((Atom*) (void*) properties) [i]);
            if (strcmp("_NET_WM_STATE_HIDDEN",
                nameString) == 0) {
                XFree(nameString);
                XFree(properties);
                return true;
            }
            XFree(nameString);
        }
    }
    XFree(properties);

    return false;
}

/**
 * This method checks "WM_STATE" for
 * window HIDDEN attribute.
 */
bool
XHelper::isWindowHiddenByWMState(const Window window) {
    Atom type; int format;
    unsigned long nItems, unusedBytes;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(
        mDisplay, "WM_STATE", False), 0, (~0L), False,
        AnyPropertyType, &type, &format, &nItems,
        &unusedBytes, &properties) == Success &&
        format == 32 && nItems > 0 &&
        (*(long*) (void*) properties != NormalState)) {
        XFree(properties);
        return true;
    }
    XFree(properties);

    return false;
}

/**
 * This method checks if a window is sticky.
 */
bool
XHelper::isWindowSticky(const Window window) {
    Atom type; int format;
    unsigned long nItems, unusedBytes;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(
        mDisplay, "_NET_WM_STATE", False), 0, (~0L), False,
        AnyPropertyType, &type, &format, &nItems,
        &unusedBytes, &properties) == Success &&
        type == XA_ATOM) {
        for (unsigned long i = 0; i < nItems; i++) {
            char* nameString = XGetAtomName(mDisplay,
                ((Atom*) (void*) properties) [i]);
            if (strcmp(nameString,
                "_NET_WM_STATE_STICKY") == 0) {
                XFree(nameString);
                XFree(properties);
                return true;
            }
            XFree(nameString);
        }
    }
    XFree(properties);

    return false;
}

/**
 * This method checks is a window is a dock.
 */
bool
XHelper::isWindowDock(const Window window) {
    Atom type; int format;
    unsigned long nItems, unusedBytes;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(
        mDisplay, "_NET_WM_WINDOW_TYPE", False), 0, (~0L),
        False, AnyPropertyType, &type, &format, &nItems,
        &unusedBytes, &properties) == Success &&
        format == 32) {
        for (int i = 0; (unsigned long)i < nItems; i++) {
            char* nameString = XGetAtomName(mDisplay,
                ((Atom*) (void*) properties) [i]);
            if (strcmp(nameString,
                "_NET_WM_WINDOW_TYPE_DOCK") == 0) {
                XFree(nameString);
                XFree(properties);
                return true;
            }
            XFree(nameString);
        }
    }
    XFree(properties);

    return false;
}

/**
 * This method scans the desktop windows list in
 * stacked order to determine if a requested window
 * is the one the mouse cursor is over.
 */
bool
XHelper::isWindowHovered(const Window window, const QPoint pos) {
    // Get info for the request.
    const long VISIBLE_WS = getVisibleWorkspace();
    const WinInfo* WININFO = getWinInfoForWindow(window);

    // Get candidate windows.
    const vector<WinInfo*> winInfos = getWinInfoList();
    const int WININFO_SIZE = winInfos.size();

    // Search candidates down from the top.
    for (int i = WININFO_SIZE - 1; i >= 0; i--) {
        // Hidden windows can't be hovered.
        const WinInfo* EACH = winInfos[i];
        if (EACH->isHidden) {
            continue;
        }

        // If the window is on a specific workspace & its not
        // the one we're displaying, we're not hovering it.
        if (VISIBLE_WS != -1 && EACH->onWorkspace != -1 &&
            VISIBLE_WS != EACH->onWorkspace) {
            continue;
        }

        // If the window doesn't contain the cursor x,y
        // position, we're not hovering it.
        if (!EACH->combinedCanvas.contains(pos)) {
            continue;
        }

        // We found the hovered window, is it the requested one?
        if (EACH->window == window) {
            return true;
        }

        // Can't get EACH->window image, assume it traps events.
        XImage* windowImage = XGetImage(mDisplay, EACH->window,
            pos.x(), pos.y(), 1, 1, XAllPlanes(), ZPixmap);
        if (!windowImage) {
            //cout << "StickyWidgetII: isWindowHovered() ASSUME blocked "
            //    "by window: 0x0" << getWindowAsHexString(
            //    EACH->window) << "." << endl;
            return false;
        } else {
            // Non transparent prevents hover of any window
            // underneath.
            if (XGetPixel(windowImage, 0, 0) != 0) {
                XDestroyImage(windowImage);
                //cout << "StickyWidgetII: isWindowHovered() blocked "
                //    "by window: 0x0" << getWindowAsHexString(
                //    EACH->window) << "." << endl;
                return false;
            //} else {
            //    cout << "StickyWidgetII: isWindowHovered() SEES "
            //        "THRU window: 0x0" << getWindowAsHexString(
            //        EACH->window) << "." << endl;
            }
            XDestroyImage(windowImage);
        }
    }

    // No windows hovered.
    return false;
}

/**
 * Place window in stack order to be immediately
 * above desktop, yet below all other windows.
 */
void
XHelper::makeWindowStayOnBottom(const Window window) {
    const Atom NET_WM_STATE = XInternAtom(mDisplay,
        "_NET_WM_STATE", False);
    const Atom NET_WM_STATE_BELOW = XInternAtom(mDisplay,
        "_NET_WM_STATE_BELOW", False);

    XEvent EVENT = { .xclient = { .type = ClientMessage,
        .window = window, .message_type = NET_WM_STATE,
        .format = 32, .data = { .l = {
            1, (long) NET_WM_STATE_BELOW, 0, 0, 0 } } } };
    XSendEvent(mDisplay, DefaultRootWindow(mDisplay), False,
        SubstructureRedirectMask | SubstructureNotifyMask, &EVENT);
    XFlush(mDisplay);
}

/**
 * Private initializer to create raw list of
 * currently active x11 windows.
 */
vector<WinInfo*>
XHelper::getWinInfoList() {
    const vector<Window> windows = getWindowsStackedList();
    const int WINDOWS_SIZE = windows.size();

    // 0 is desktop, add up.
    vector<WinInfo*> winInfoVector;
    for (int i = 0; i < WINDOWS_SIZE; i++) {
        winInfoVector.emplace_back(
            getWinInfoForWindow(windows[i])
        );
    }
    return winInfoVector;
}

/**
 * Getter to return WinInfo* for a Window.
 */
WinInfo*
XHelper::getWinInfoForWindow(const Window window) {
    WinInfo* winInfo = new WinInfo();
    winInfo->window = window;

    // Set StickyWindow client rect x-y Pos.
    int xCoord = 0;
    int yCoord = 0;
    Window unused;
    XTranslateCoordinates(mDisplay, winInfo->window,
        DefaultRootWindow(mDisplay), 0, 0, &xCoord,
            &yCoord, &unused);
    winInfo->windowCanvas.setX(xCoord);
    winInfo->windowCanvas.setY(yCoord);

    // Set StickyWindow canvas rect w-h QSize.
    const XWindowAttributes wAttrs =
        getWindowAttributes(winInfo->window);
    winInfo->windowCanvas.setWidth(wAttrs.width);
    winInfo->windowCanvas.setHeight(wAttrs.height);

    // Set StickyWindow canvas offset-from-titlebar.
    winInfo->canvasOffset.setX(wAttrs.x);
    winInfo->canvasOffset.setY(wAttrs.y);

    // Determine combine window - titlebar & draw area.
    const int OFFSET_X = winInfo->canvasOffset.x();
    const int OFFSET_Y = winInfo->canvasOffset.y();

    winInfo->combinedCanvas.setX(
        winInfo->windowCanvas.x() - OFFSET_X);
    winInfo->combinedCanvas.setY(
        winInfo->windowCanvas.y() - OFFSET_Y);
    winInfo->combinedCanvas.setWidth(
        winInfo->windowCanvas.width() + OFFSET_X);
    winInfo->combinedCanvas.setHeight(
        winInfo->windowCanvas.height() + OFFSET_Y);

    // Set all other WinInfo fields.
    winInfo->onWorkspace = getWindowWorkspace(winInfo->window);
    winInfo->mapState = wAttrs.map_state;

    winInfo->isSticky = (winInfo->onWorkspace == -1) ?
        true : isWindowSticky(winInfo->window);
    winInfo->isDock = isWindowDock(winInfo->window);
    winInfo->isHidden = isWindowHidden(winInfo->window);

    return winInfo;
}

/**
 * Helper to return Window as Hex value.
 */
string
XHelper::getWindowAsHexString(const Window window) {
    return string(format("0x0{:x}", (int) window));
}

/**
 * Debug method prints all WinInfo structs.
 */
void
XHelper::logAllWinInfoStructs() {
    const vector<WinInfo*> winInfos = getWinInfoList();
    const int WININFO_SIZE = winInfos.size();

    // 0 is desktop, print down from top.
    logWinInfoStructColumns();
    for (int i = WININFO_SIZE - 1; i >= 0; i--) {
        logWinInfo(winInfos[i]);
    }
}

/**
 * Debug method prints column headings for
 * WinInfo structs.
 */
void
XHelper::logWinInfoStructColumns() {
    cout << endl << XCOLOR_GREEN <<
        "---window---  Titlebar Name"
        "                             WS  Map "
        "---Position--  ----Size-----  "
        "---Offset----  Attributes" <<
        XCOLOR_NORMAL << endl;
}

/**
 * Debug method prints a requested windows
 * WinInfo struct.
 */
void
XHelper::logWinInfo(const WinInfo* winInfo) {
    printf("[0x%08lx]  %s  %2i  %2i  %5i , %-5i  %5i , %-5i  %5i "
        ", %-5i  %s%s%s\n",
        winInfo->window, getWindowTitle(winInfo->window).c_str(),
        winInfo->onWorkspace, winInfo->mapState,
        (int) winInfo->windowCanvas.x(),
        (int) winInfo->windowCanvas.y(),
        (int) winInfo->windowCanvas.width(),
        (int) winInfo->windowCanvas.height(),
        (int) winInfo->canvasOffset.x(),
        (int) winInfo->canvasOffset.y(),
        winInfo->isDock ? "dock " : "",
        winInfo->isSticky ? "sticky " : "",
        winInfo->isHidden ? "hidden" : "");
}

/**
 * This method drains & debugs pending display events.
 */
void
XHelper::debugX11EventQueue() {
    XFlush(mDisplay);
    XEvent event;
    while (XPending(mDisplay)) {
        XNextEvent(mDisplay, &event);
        const XAnyEvent* EVENT = (XAnyEvent*) &event;
        debugXAnyEvent(EVENT);
    }
}
/**
 * Helper method to debug XAnyEvent.
 */
void
XHelper::debugXAnyEvent(const XAnyEvent* event) {
    const string THIS_SERIAL = string(format("{:09d}",
        event->serial));
    mEventSerialString = THIS_SERIAL == mPrevEventSerialString ?
        "     " : THIS_SERIAL;
    mPrevEventSerialString = THIS_SERIAL;

    // Type = 3; KeyRelease.
    if (event->type == KeyRelease) {
        debugXKeyEvent((const XKeyEvent*) event);
        return;
    }

    // Type = 12; Expose.
    if (event->type == Expose) {
        debugXExposeEvent((const XExposeEvent*) event);
        return;
    }

    // Type = 17; DestroyNotify.
    if (event->type == DestroyNotify) {
        debugXDestroyWindowEvent((const XDestroyWindowEvent*)
            event);
        return;
    }

    // Type = 18; UnmapNotify.
    if (event->type == UnmapNotify) {
        debugXUnmapEvent((const XUnmapEvent*) event);
        return;
    }

    // Type = 19; MapNotify.
    if (event->type == MapNotify) {
        debugXMapEvent((const XMapEvent*) event);
        return;
    }

    // Type = 21; ReparentNotify.
    if (event->type == ReparentNotify) {
        debugXReparentEvent((const XReparentEvent*) event);
        return;
    }

    // Type = 22; ConfigureNotify.
    if (event->type == ConfigureNotify) {
        debugXConfigureEvent((const XConfigureEvent*) event);
        return;
    }

    // Type = 28; PropertyNotify.
    if (event->type == PropertyNotify) {
        debugXPropertyEvent((const XPropertyEvent*) event);
        return;
    }

    // Type = 33; ClientMessage.
    if (event->type == ClientMessage) {
        debugXClientMessageEvent((const XClientMessageEvent*)
            event);
        return;
    }

    // Type = 6; MotionNotify, ignore - too many.
    if (event->type == MotionNotify) {
        return;
    }

    printf("XAnyEvent            W : 0x%08lx"
        " %9s  %05d"
        "  Type: %02d                    "
        "                  ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event, event->type,
        XPending(event->display));
}

/**
 * Helper method to debug XKeyEvent.
 */
void
XHelper::debugXKeyEvent(const XKeyEvent* event) {
    printf("XKeyEvent            W : 0x%08lx"
        " %9s  %05d"
        "  @ %05d x %05d"
        "                               ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        event->x, event->y,
        XPending(event->display));
}

/**
 * Helper method to debug XExposeEvent.
 */
void
XHelper::debugXExposeEvent(const XExposeEvent* event) {
    printf("XExposeEvent         W : 0x%08lx"
        " %9s  %05d"
        "  %05d x %05d - %05d x %05d  count: %03d     ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        event->x, event->y, event->width, event->height,
        event->count, XPending(event->display));
}

/**
 * Helper method to debug XDestroyWindowEvent.
 */
void
XHelper::debugXDestroyWindowEvent(const XDestroyWindowEvent*
    event) {
    printf("XDestroyWindowEvent  W : 0x%08lx"
        " %9s  %05d"
        "                                                ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XPending(event->display));
}

/**
 * Helper method to debug XUnmapEvent.
 */
void
XHelper::debugXUnmapEvent(const XUnmapEvent* event) {
    printf("XUnmapEvent          W : 0x%08lx"
        " %9s  %05d"
        "                                                ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XPending(event->display));
}

/**
 * Helper method to debug XMapEvent.
 */
void
XHelper::debugXMapEvent(const XMapEvent* event) {
    printf("XMapEvent            W : 0x%08lx"
        " %9s  %05d"
        "                                                ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XPending(event->display));
}

/**
 * Helper method to debug XReparentEvent.
 */
void
XHelper::debugXReparentEvent(const XReparentEvent* event) {
    printf("XReparentEvent       W : 0x%08lx"
        " %9s  %05d"
        "  %05d x %05d"
        "                                 ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        event->x, event->y,
        XPending(event->display));
}

/**
 * Helper method to debug XConfigureEvent.
 */
void
XHelper::debugXConfigureEvent(const XConfigureEvent* event) {
    int posX; int posY; Window unused;
    XTranslateCoordinates(mDisplay, event->window,
        RootWindow(mDisplay, DefaultScreen(mDisplay)),
        0, 0, &posX, &posY, &unused);

    printf("XConfigureEvent      W : 0x%08lx"
        " %9s  %05d"
        "  %05d x %05d - %05d x %05d"
        "                 ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        posX, posY, event->width, event->height,
        XPending(event->display));
}

/**
 * Helper method to debug XPropertyEvent.
 */
void
XHelper::debugXPropertyEvent(const XPropertyEvent* event) {
    printf("XPropertyEvent       W : 0x%08lx"
        " %9s  %05d"
        "  [ %-35s ]"
        "       ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XGetAtomName(event->display, event->atom),
        XPending(event->display));
}

/**
 * Helper method to debug XClientMessageEvent.
 */
void
XHelper::debugXClientMessageEvent(const XClientMessageEvent*
    event) {
    printf("XClientMessageEvent  W : 0x%08lx"
        " %9s  %05d"
        "                                                ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XPending(event->display));
}
