
#pragma once

/**
 * XHelper provides common X related methods.
 *
 */
class XHelper {

    typedef int MapState;

    public:
        XHelper();

        /**
         * This method traps and handles X11 errors.
         */
        static int handleX11ErrorEvent(Display* display,
            XErrorEvent* event);

        /**
         * This method returns the Window Managers name.
         */
        string getWindowManagerName();

        /**
         * Helper method to check if the DM can report
         * information about the WM.
         */
        bool canDisplayReportWMName();


        /**
         * Helper method to get the Root Window of the DM.
         */
        Window getRootWindowFromDisplay();

        /**
         * Helper method to get the WM Name from the
         * DM's Root Window.
         */
        string getWMNameFromRootWindow(const Window rootWindow);

        /**
         * This method determines if a compositor is running.
         */
        bool isACompositorRunning();

        /**
         * This method checks if the desktop is currently
         * being shown, (which hides all windows).
         */
        bool isDesktopShowing();

        /**
         * This method returns the number of the current workspace,
         * where the OS allows multiple / virtual workspaces.
         * result == -1 is all windows are visible.
         */
        long getVisibleWorkspace();

        /**
         * Method returns a a list of active X11 windows
         * in stacking order.
         */
        vector<Window> getWindowsStackedList();

        /**
         * Method returns if a window is in the list
         * of active X11 windows.
         */
        bool isWindowInStackedList(const Window window);

        /**
         * This method waits until a window is in the list
         * of active X11 windows.
         */
        bool waitForWindowInStackedList(const Window window,
            const int maxWaitTimeMS);

        /**
         * This method waits until a window is in the list of
         * active X11 windows and mapped or unmapped as requested.
         */
        bool waitForWindowMapState(const Window window,
            const MapState mapState, const int maxWaitTimeMS);

        /**
         * This method waits until a window is in the list of
         * active X11 windows and @ requested position.
         */
        bool waitForWindowMove(const Window window,
            const QPoint position, const int maxWaitTimeMS);

        /**
         * Getter to return WinInfo* for a Window.
         */
        int getWindowStackNumber(const Window window);

        /**
         * Getter for Window size attributes.
         */
        XWindowAttributes getWindowAttributes(
            const Window window);

        /**
         * Sets window titlebar, border to desired visibility.
         */
        void setWindowBorderState(const Window window,
            const bool state);

        /**
         * This method returns a 40-char window title string.
         *    Replace unprintables with SPACE.
         */
        string getWindowTitle(const Window window);

        /**
         * This method determines which workspace a
         * window is visible on. result == -1 means all.
         */
        long getWindowWorkspace(const Window window);

        /**
         * This method sets the workspace value for a window.
         */
        void setWindowWorkspace(const Window window,
            const long workspace);

        /**
         * This method checks if a window is hidden.
         */
        bool isWindowHidden(const Window window);

        /**
         * This method checks "_NET_WM_STATE" for
         * window HIDDEN attribute.
         */
        bool isWindowHiddenByNetWMState(const Window window);

        /**
         * This method checks "WM_STATE" for
         * window HIDDEN attribute.
         */
        bool isWindowHiddenByWMState(const Window window);

        /**
         * This method checks if a window is sticky.
         */
        bool isWindowSticky(const Window window);

        /**
         * This method checks is a window is a dock.
         */
        bool isWindowDock(const Window window);

        /**
         * This method scans the desktop windows list in
         * stacked order to determine if a requested window
         * is the one the mouse cursor is over.
         */
        bool isWindowHovered(const Window window,
            const QPoint pos);

        /**
         * Place window in stack order to be immediately
         * above desktop, yet below all other windows.
         */
        void makeWindowStayOnBottom(const Window window);

        /**
         * Private initializer to create raw list of
         * currently active x11 windows.
         */
        vector<WinInfo*> getWinInfoList();

        /**
         * Getter to return WinInfo* for a Window.
         */
        WinInfo* getWinInfoForWindow(const Window window);

        /**
         * Helper to return Window as Hex value.
         */
        string getWindowAsHexString(const Window window);

        /**
         * Debug method prints all WinInfo structs.
         */
        void logAllWinInfoStructs();

        /**
         * Debug method prints column headings for
         * WinInfo structs.
         */
        void logWinInfoStructColumns();

        /**
         * Debug method prints a requested windows
         * WinInfo struct.
         */
        void logWinInfo(const WinInfo* winInfo);

        /**
         * This method drains & debugs pending display events.
         */
        void debugX11EventQueue();

        /**
         * Helper method to debug XAnyEvent.
         */
        void debugXAnyEvent(const XAnyEvent* event);

        /**
         * Helper methods to debug XEvents.
         */
        void debugXKeyEvent(const XKeyEvent* event);
        void debugXExposeEvent(const XExposeEvent* event);
        void debugXDestroyWindowEvent(const XDestroyWindowEvent*
            event);
        void debugXUnmapEvent(const XUnmapEvent* event);
        void debugXMapEvent(const XMapEvent* event);
        void debugXReparentEvent(const XReparentEvent* event);
        void debugXConfigureEvent(const XConfigureEvent* event);
        void debugXPropertyEvent(const XPropertyEvent* event);
        void debugXClientMessageEvent(const XClientMessageEvent*
            event);

    private:
        // Members.
        string mPrevEventSerialString = "";
        string mEventSerialString = "         ";

        Atom mAtomDMSupportsWMCheck { };
        Atom mAtomGetWMName { };
        Atom mAtomGetUTF8String { };
};
