
#include "Global.h"

/**
 * StickyWindow class wraps an x11 Window object.
 *
 */
StickyWindow::StickyWindow() {
    // Set font for layouts.
    mFont = XftFontOpenName(mDisplay, DefaultScreen(
        mDisplay), TIME_DISPLAY_FONT);

    mDeleteMessage = XInternAtom(mDisplay,
        "WM_DELETE_WINDOW", False);
    setX11Window(createX11Window());
}

StickyWindow::~StickyWindow() {
    if (mFont) {
        XftFontClose(mDisplay, mFont);
        mFont = nullptr;
    }

    if (mX11Window != None) {
        XUnmapWindow(mDisplay, mX11Window);
        XDestroyWindow(mDisplay, mX11Window);
        mX11Window = None;
    }
}

/**
 * This method returns StickyWindows internal x11 window.
 */
Window
StickyWindow::getX11Window() {
    return mX11Window;
}

/**
 * Overriden show() method ensures we stay on bottom
 * when window is "stuck", window border state != visible.
 */
void
StickyWindow::show() {
    XMapWindow(mDisplay, mX11Window);
    mXHelper->waitForWindowMapState(mX11Window, IsViewable, 5000);

    // Set window below all while "stuck" (borderless).
    if (!mSettingsHelper->isWindowPinned()) {
        mXHelper->makeWindowStayOnBottom(mX11Window);
    }
}

/**
 * Overriden hide() method.
 */
void
StickyWindow::hide() {
    XUnmapWindow(mDisplay, mX11Window);
    mXHelper->waitForWindowMapState(mX11Window, IsUnmapped, 5000);
}

/**
 * Overriden draw() method ensures we have a transparent
 * window with SettingsButton visible on mouse hover.
 */
void
StickyWindow::draw() {
    const double WIDTH = mSettingsHelper->getWindowWidth();
    const double HEIGHT = mSettingsHelper->getWindowHeight();

    // Create a 1x1 pixmap to act as a solid color source.
    const XRenderPictFormat* RENDER_FORMAT =
        XRenderFindVisualFormat(mDisplay, mVisualInfoStruct.visual);
    if (!RENDER_FORMAT) {
        cout << endl << XCOLOR_YELLOW << "StickyWindow: Unable "
            "to draw() StickyWidgetII lacking Visual Format." <<
            XCOLOR_NORMAL << endl;
        return;
    }

    // Draw entire draw canvas transparent.
    const Picture RENDER_PICTURE = XRenderCreatePicture(
        mDisplay, mX11Window, RENDER_FORMAT, 0, nullptr);
    XRenderFillRectangle(mDisplay, PictOpSrc,
        RENDER_PICTURE, &TRANSPARENT_RCOLOR, 0, 0, WIDTH, HEIGHT);

    // Draw background in window.
    const Pixmap RENDER_PIXMAP = XCreatePixmap(mDisplay,
        mX11Window, 1, 1, 32);
    const Picture BACKGROUND_R_PICTURE = XRenderCreatePicture(
        mDisplay, RENDER_PIXMAP, RENDER_FORMAT, 0, nullptr);
    XRenderFillRectangle(mDisplay, PictOpSrc,
        BACKGROUND_R_PICTURE, &WHITE_RCOLOR, 0, 0, 1, 1);

    XRenderFillRectangle(mDisplay, PictOpOver, RENDER_PICTURE,
        &WHITE_RCOLOR, 10, 10, WIDTH - 20, HEIGHT - 20);
    XRenderFillRectangle(mDisplay, PictOpOver, RENDER_PICTURE,
        &BLUE_RCOLOR, 12, 12, WIDTH - 24, HEIGHT - 24);
    XRenderFillRectangle(mDisplay, PictOpOver, RENDER_PICTURE,
        &WHITE_RCOLOR, 14, 14, WIDTH - 28, HEIGHT - 28);
    XRenderFreePicture(mDisplay, BACKGROUND_R_PICTURE);

    // Draw Time Text.
    const QString TEXT = QString::fromStdString(getCurrentTime());
    const int TEXT_WIDTH = getStringPixelWidth(TEXT);
    const int TEXT_HEIGHT = getStringPixelHeight(TEXT);
    const int TEXT_X = (WIDTH - TEXT_WIDTH) / 2;
    const int TEXT_Y = (HEIGHT - TEXT_HEIGHT) / 2 + TEXT_HEIGHT;
    const string TEXT_STD_STRING = TEXT.toStdString();
    const char* TEXT_CHARS = TEXT_STD_STRING.c_str();

    XftDraw* xft_draw = XftDrawCreate(mDisplay, mX11Window,
        mVisualInfoStruct.visual, mColormap);
    XftDrawStringUtf8(xft_draw, &BLACK_FCOLOR, mFont,
        TEXT_X, TEXT_Y, (FcChar8*) TEXT_CHARS,
        strlen(TEXT_CHARS));
    xft_draw = nullptr;

    // Define & draw settings button.
    if (mSettingsButtonVisible) {
        // Get settings button position & color.
        const XRenderColor BUTTON_COLOR =
            isSettingsButtonPressed() ? GRAY_RCOLOR : WHITE_RCOLOR;
        const int BUTTON_X = WIDTH - BUTTON_WIDTH -1;
        const int BUTTON_Y = 1;

        const XRenderPictureAttributes PIC_ATTR = {
            .poly_edge = PolyEdgeSmooth };
        const Picture CANVAS = XRenderCreatePicture(mDisplay,
            mX11Window, XRenderFindStandardFormat(mDisplay,
            PictStandardARGB32), CPPolyEdge, &PIC_ATTR);

        // Settings button is square white button, indented
        // square black margin, and central settings button
        // square is colored based on pressed state.
        XRenderFillRectangle(mDisplay, PictOpOver, CANVAS,
            &WHITE_RCOLOR, BUTTON_X, BUTTON_Y, BUTTON_WIDTH,
            BUTTON_HEIGHT);
        XRenderFillRectangle(mDisplay, PictOpOver, CANVAS,
            &BLACK_RCOLOR, BUTTON_X + 1, BUTTON_Y + 1,
            BUTTON_WIDTH - 2, BUTTON_HEIGHT - 2);
        XRenderFillRectangle(mDisplay, PictOpOver, CANVAS,
            &BUTTON_COLOR, BUTTON_X + 3 , BUTTON_Y + 3,
            BUTTON_WIDTH - 6, BUTTON_HEIGHT - 6);

        XRenderFreePicture(mDisplay, CANVAS);
    }

    // Cleanup.
    XRenderFreePicture(mDisplay, RENDER_PICTURE);
    XFreePixmap(mDisplay, RENDER_PIXMAP);
}

/**
 * Overriden resize() method ensures we remember window
 * position & size on restarts.
 *
 * Adjusts clickable settings button position & its Input
 * Shape Region to the new top-right location.
 */
void
StickyWindow::resize(const int xPos, const int yPos,
    const int width, const int height) {
    // Save the workspace, pos & size for later positioning.
    const int WORKSPACE = mXHelper->getWindowWorkspace(mX11Window);
    mSettingsHelper->setWindowWorkspace(WORKSPACE);
    //cout << "StickyWindow::resize() Saves resized workspace " <<
    //    WORKSPACE << "." << endl;

    mSettingsHelper->setWindowXPos(xPos);
    mSettingsHelper->setWindowYPos(yPos);
    mSettingsHelper->setWindowWidth(width);
    mSettingsHelper->setWindowHeight(height);

    // Reset position hints on resize.
    XSizeHints* hints = XAllocSizeHints();
    if (hints) {
        hints->flags = USPosition | PMinSize;
        hints->x = xPos;
        hints->y = yPos;
        hints->min_width = (int)
            mSettingsHelper->getWindowMinimumWidth();
        hints->min_height = (int)
            mSettingsHelper->getWindowMinimumHeight();
        XSetWMNormalHints(mDisplay, mX11Window, hints);
        XFree(hints);
    }

    // Set entire draw area as transparent to mouse clicks.
    XRectangle SBUTTON_IREGION { .x = (short) xPos,
        .y = (short) yPos, .width = (unsigned short) width,
        .height = (unsigned short) height };
    const XserverRegion REGION = XFixesCreateRegion(
        mDisplay, &SBUTTON_IREGION, 1);
    XFixesSetWindowShapeRegion(mDisplay, mX11Window,
        ShapeInput, 0, 0, REGION);
    XFixesDestroyRegion(mDisplay, REGION);

    // Expose the settings button visually during drags.
    setSettingsButtonVisibility(true);
    draw();
}

/**
 * Getter for the settings button hover state.
 */
bool
StickyWindow::isSettingsButtonHovered(const QPoint pos) {
    // Get Settings button position in window.
    const int BORDER_ADJUST_SIZE = mSettingsHelper->
        isWindowPinned() ? 1 : 0;

    const QRect* SETTINGS_RECT = new QRect(
        mSettingsHelper->getWindowWidth() - BUTTON_WIDTH -
            BORDER_ADJUST_SIZE,
        BORDER_ADJUST_SIZE, BUTTON_WIDTH, BUTTON_HEIGHT);

    return SETTINGS_RECT->contains(pos);
}

/**
 * Getter for the settings button press state.
 */
bool
StickyWindow::isSettingsButtonPressed() {
    return mSettingsButtonClicked;
}

/**
 * Setter for the settings button press state.
 */
void
StickyWindow::setSettingsButtonPressed(const bool clicked) {
    if (mSettingsButtonClicked != clicked) {
        mSettingsButtonClicked = clicked;
    }
}

/**
 * Setter for settings button visibility state.
 */
void
StickyWindow::setSettingsButtonVisibility(
    const bool visibility) {
    if (mSettingsButtonVisible != visibility) {
        mSettingsButtonVisible = visibility;
        draw();
    }
}

/**
 * Switch between window border state where titlebar &
 * border displayed or not.
 */
void
StickyWindow::onSettingsButtonClicked() {
    // Toggle app border state.
    mSettingsHelper->setWindowPinned(
        !mSettingsHelper->isWindowPinned());

    XUnmapWindow(mDisplay, mX11Window);
    XDestroyWindow(mDisplay, mX11Window);

    setX11Window(createX11Window());
}

/**
 * This method updates the clocks time string for draw().
 */
void
StickyWindow::setClockDateTime() {
    const string CURRENT_MINUTE = getCurrentMinute();

    if (mTimerPreviousMinute == "" ||
        mTimerPreviousMinute != CURRENT_MINUTE) {
        mTimerPreviousMinute = CURRENT_MINUTE;
        draw();
    }
}

/**
 * Main X11 event cycle Handler.
 */
void
StickyWindow::run() {
    // Set timer and start loop.
    Clock::time_point mCursorWatcherStart = Clock::now();

    while (true) {
        // Check if time to trigger cursorWatcher.
        Clock::time_point mCursorWatcherEnd = Clock::now();
        const chrono::milliseconds DURATION =
            chrono::duration_cast<chrono::milliseconds>
                (mCursorWatcherEnd - mCursorWatcherStart);
        if (DURATION > CURSOR_WATCHER_DELAY_MS) {
            cursorWatcherThread();
            mCursorWatcherStart = Clock::now();
        }

        // Time to process xEvents. Close requested?
        if (handleX11EventQueue()) {
            break;
        }
    }
}

/**
 * Create a new X11 window with appropriate decorations.
 */
Window
StickyWindow::createX11Window() {
    // If Widget first time run, center position.
    if (mSettingsHelper->getWindowXPos() == -1 &&
        mSettingsHelper->getWindowYPos() == -1) {
        centerWindowOnFirstRun();
    }

    // Adjust position accounting for window decoration sizes.
    if (mSettingsHelper->isWindowPinned() &&
        mXHelper->getWindowManagerName() == "Xfwm4") {
        adjustXfwm4WindowPosWhenPinned();
    }

    // Create window @ position & size.
    XSetWindowAttributes wAttrs;
    wAttrs.colormap = mColormap;
    wAttrs.border_pixel = 0;
    wAttrs.event_mask = OBSERVABLE_EVENTS;

    mX11Window = XCreateWindow(mDisplay, RootWindow(mDisplay,
        mVisualInfoStruct.screen), mSettingsHelper->getWindowXPos(),
        mSettingsHelper->getWindowYPos(), mSettingsHelper->
        getWindowWidth(), mSettingsHelper->getWindowHeight(),
        1, mVisualInfoStruct.depth, InputOutput,
        mVisualInfoStruct.visual, CWColormap | CWEventMask |
        CWBorderPixel, &wAttrs);

    if (mX11Window == None) {
        cout << endl << XCOLOR_RED << "StickyWindow: X11 failed "
            "to create a StickyWidgetII window - Fatal." <<
            XCOLOR_NORMAL << endl << endl;
        return mX11Window;
    }

    // Filter events we care to see in event loop.
    XSelectInput(mDisplay, mX11Window, OBSERVABLE_EVENTS);
    XSetWMProtocols(mDisplay, mX11Window, &mDeleteMessage, 1);

    // Set window Size Hints, position & minimum size.
    XSizeHints* hints = XAllocSizeHints();
    if (hints) {
        hints->flags = USPosition | PMinSize;
        hints->x = mSettingsHelper->getWindowXPos();
        hints->y = mSettingsHelper->getWindowYPos();
        hints->min_width = (int) mSettingsHelper->
            getWindowMinimumWidth();
        hints->min_height = (int) mSettingsHelper->
            getWindowMinimumHeight();
        XSetWMNormalHints(mDisplay, mX11Window, hints);
        XFree(hints);
    }

    // Set the window title.
    char* APP_NAME_CHARPTR = strdup(APP_NAME);
    XSetStandardProperties(mDisplay, mX11Window, APP_NAME_CHARPTR,
        APP_NAME_CHARPTR, None, nullptr, 0, nullptr);

    // Set the window icon.
    const Atom ICON_ATOM = XInternAtom(mDisplay,
        "_NET_WM_ICON", False);
    XChangeProperty(mDisplay, mX11Window, ICON_ATOM, XA_CARDINAL,
        32, PropModeReplace, reinterpret_cast<unsigned char*>
        (mIconWrapper->getPngData().data()),
        mIconWrapper->getPngData().size());

    // Set icon name strings.
    XClassHint* classHint = XAllocClassHint();
    if (classHint) {
        classHint->res_class = APP_NAME_CHARPTR;
        classHint->res_name = APP_NAME_CHARPTR;
        XSetClassHint(mDisplay, mX11Window, classHint);
        XFree(classHint);
    }
    XTextProperty iconProperty;
    XStringListToTextProperty(&APP_NAME_CHARPTR, 1, &iconProperty);
    XSetWMIconName(mDisplay, mX11Window, &iconProperty);

    // Set window workspave & border state before showing.
    const int WORKSPACE = mSettingsHelper->getWindowWorkspace();
    mXHelper->setWindowWorkspace(mX11Window, WORKSPACE);
    mXHelper->setWindowBorderState(mX11Window,
        mSettingsHelper->isWindowPinned());

    show();

    // If the decorated window is shown, save the canvas
    // offsets relative to window 0, 0 for later positioning.
    if (mSettingsHelper->isWindowPinned()) {
        const WinInfo* W = mXHelper->getWinInfoForWindow(mX11Window);
        if (W) {
            mSettingsHelper->setCanvasXPos(W->canvasOffset.x());
            mSettingsHelper->setCanvasYPos(W->canvasOffset.y());
        }
    }

    return mX11Window;
}

/**
 * Determine centered position on screen for first
 * time widget is run.
 */
void
StickyWindow::centerWindowOnFirstRun() {
    const int SCREEN_WIDTH = WidthOfScreen(
        DefaultScreenOfDisplay(mDisplay));
    const int SCREEN_HEIGHT = HeightOfScreen(
        DefaultScreenOfDisplay(mDisplay));

    mSettingsHelper->setWindowXPos((SCREEN_WIDTH -
        mSettingsHelper->getWindowWidth()) / 2);
    mSettingsHelper->setWindowYPos((SCREEN_HEIGHT -
        mSettingsHelper->getWindowHeight()) / 2);
/*
    cout << "Screen Width  : [ " << SCREEN_WIDTH << " ]." << endl;
    cout << "Screen Height : [ " << SCREEN_HEIGHT << " ]." << endl;
    cout << "Window x / y  : [ " << mSettingsHelper->
        getWindowXPos() << " , " << mSettingsHelper->
        getWindowYPos() << " ]." << endl;
    cout << "Window w / h  : [ " << mSettingsHelper->
        getWindowWidth() << " ] , [ " << mSettingsHelper->
        getWindowHeight() << " ]." << endl;
*/
}

/**
 * Adjust window positioning when unsticking window
 * & using xfwm4 window manager.
 */
void
StickyWindow::adjustXfwm4WindowPosWhenPinned() {
    mSettingsHelper->setWindowXPos(mSettingsHelper->
        getWindowXPos() - mSettingsHelper->getCanvasXPos());
    mSettingsHelper->setWindowYPos(mSettingsHelper->
        getWindowYPos() - mSettingsHelper->getCanvasYPos());
/*
    cout << "x / y Canvas Offset : [ " << mSettingsHelper->
        getCanvasXPos() << " , " << mSettingsHelper->
        getCanvasYPos() << " ]." << endl;
    cout << "x / y Parent Pos    : [ " << mSettingsHelper->
        getWindowXPos() << " , " << mSettingsHelper->
            getWindowYPos() << " ]." << endl;
*/
}

/**
 * This method sets StickyWindows internal x11 window.
 */
void 
StickyWindow::setX11Window(const Window window) {
    mX11Window = window;
}

/**
 * Main X11 Event handler.
 */
bool
StickyWindow::handleX11EventQueue() {
    XEvent event;

    while (XPending(mDisplay)) {
        XNextEvent(mDisplay, &event);

        // const XAnyEvent* EVENT = (XAnyEvent*) &event;
        // mXHelper->debugXAnyEvent(EVENT);

        // Type = 33; ClientMsg Close event.
        if (event.type == ClientMessage) {
            if (event.xclient.data.l[0] == mDeleteMessage) {
                return true;
            }
            continue;
        }

        // Type = 28; Workspace property change.
        if (event.type == PropertyNotify) {
            onPropertyNotify(event.xproperty);
            continue;
        }

        // Type = 12; Expose.
        if (event.type == Expose) {
            draw();
            continue;
        }

        // Type = 22; ConfigureNotify.
        if (event.type == ConfigureNotify) {
            int posX; int posY; Window unused;
            XTranslateCoordinates(mDisplay, event.xconfigure.window,
                RootWindow(mDisplay, DefaultScreen(mDisplay)),
                0, 0, &posX, &posY, &unused);
            resize(posX, posY, event.xconfigure.width,
                event.xconfigure.height);
            continue;
        }
    }
    return false;
}

/**
 * Timer callback to detect settings button clicks.
 */
void
StickyWindow::cursorWatcherThread() {
    // Update clock time.
    setClockDateTime();

    // If can't find cursor location, exit.
    if (!mXHelper->isWindowInStackedList(mX11Window)) {
        setSettingsButtonPressed(false);
        return;
    }

    Window root, child;
    int rootX, rootY, winX, winY;
    unsigned int mask;
    if (!XQueryPointer(mDisplay, mX11Window, &root,
        &child, &rootX, &rootY, &winX, &winY, &mask)) {
        setSettingsButtonPressed(false);
        return;
    }

    // Set widget settings button visibility state.
    const bool IS_WINDOW_HOVERED = mXHelper->isWindowHovered(
        mX11Window, QPoint(rootX, rootY));
    setSettingsButtonVisibility(IS_WINDOW_HOVERED);

    // Switch cursor to ours when hovering settings button.
    if (isSettingsButtonHovered(QPoint(winX, winY))) {
        XGrabPointer(mDisplay, mX11Window, False,
            ButtonPressMask | ButtonReleaseMask |
            PointerMotionMask, GrabModeAsync, GrabModeAsync,
            None, None, CurrentTime);
    } else {
        XUngrabPointer(mDisplay, CurrentTime);
    }

    // If not mouse clicked.
    if (!(mask & Button1Mask)) {
        setSettingsButtonPressed(false);
        return;
    }

    // If we're waiting to be unclicked.
    if (isSettingsButtonPressed()) {
        return;
    }

    // When mouse unclicked, if hovered over widget settings
    // button, trigger it's click() handler.
    if (IS_WINDOW_HOVERED) {
        if (isSettingsButtonHovered(QPoint(winX, winY))) {
            onSettingsButtonClicked();
        }
    }

    // Restart cursorWatcherThread timer & done.
    mClickStart = Clock::now();
    setSettingsButtonPressed(true);
}

/**
 * Getter for current time.
 */
string
StickyWindow::getCurrentTime() {
    const time_t time = std::time(0);
    const tm* now = localtime(&time);

    const string HOUR = to_string(now->tm_hour);
    const string MINUTE = to_string(now->tm_min);

    return addLeadZeroToNN(HOUR) + ":" +
        addLeadZeroToNN(MINUTE);
}

/**
 * Getter for current minute.
 */
string
StickyWindow::getCurrentMinute() {
    const time_t time = std::time(0);
    const tm* now = localtime(&time);

    const string MINUTE = to_string(now->tm_min);

    return addLeadZeroToNN(MINUTE);
}

/**
* Helper to display leading 0's for Hour & minute.
 */
string
StickyWindow::addLeadZeroToNN(const string NN) {
    return NN.length() == 0 ? "00" :
        NN.length() == 1 ? "0" + NN : NN;
}

/**
 * This method returns pixel width of a text string.
 */
int
StickyWindow::getStringPixelWidth(const QString textString) {
    const string T = textString.toStdString();

    XGlyphInfo textExtents;
    XftTextExtents8(mDisplay, mFont, (const FcChar8*)
        T.c_str(), T.length(), &textExtents);

    return textExtents.width;
}

/**
 * This method returns pixel height of a text string.
 */
int
StickyWindow::getStringPixelHeight(const QString textString) {
    const string T = textString.toStdString();

    XGlyphInfo textExtents;
    XftTextExtents8(mDisplay, mFont, (const FcChar8*)
        T.c_str(), T.length(), &textExtents);

    return textExtents.height;
}

/**
 * This method saves the window workspace when changed.
 */
void
StickyWindow::onPropertyNotify(const XPropertyEvent& event) {
    char* atomName = XGetAtomName(event.display, event.atom);
    if (string(atomName) != "_NET_WM_DESKTOP") {
        XFree(atomName);
        return;
    }

    // If user changes workspace of window via gui panel.
    mSettingsHelper->setWindowWorkspace(mXHelper->
        getWindowWorkspace(mX11Window));
}
