
#pragma once

/**
 * StickyWindow class wraps an x11 Window object.
 *
 */
class StickyWindow {

    public:
        static inline const long OBSERVABLE_EVENTS =
            ConfigureNotify | StructureNotifyMask |
            ExposureMask | PropertyChangeMask;

        // Define settings button.
        static inline const int BUTTON_WIDTH = 24;
        static inline const int BUTTON_HEIGHT = 24;

        static inline constexpr const char* TIME_DISPLAY_FONT =
            "Serif-38:bold";

        // Define draw colors.
        static inline constexpr XftColor BLACK_FCOLOR = {
            .pixel = 0x0, .color = { .red = 0xff, .green = 0xff,
                .blue = 0xff, .alpha = 0xffff } };

        static inline constexpr XRenderColor TRANSPARENT_RCOLOR =
            { 0x0000, 0x0000, 0x0000, 0x0000 };

        static inline constexpr XRenderColor BLACK_RCOLOR =
            { 0x0000, 0x0000, 0x0000, 0xffff };
        static inline constexpr XRenderColor WHITE_RCOLOR =
            { 0xffff, 0xffff, 0xffff, 0xffff };

        static inline constexpr XRenderColor BLUE_RCOLOR =
            { 0x0000, 0x0000, 0xffff, 0xffff };
        static inline constexpr XRenderColor GRAY_RCOLOR =
            { 0xd800, 0xd500, 0xd200, 0xffff };

        static inline constexpr chrono::milliseconds
            CURSOR_WATCHER_DELAY_MS{50};

        // Constructor.
        StickyWindow();
        ~StickyWindow();

        /**
         * This method returns StickyWindows internal x11 window.
         */
        Window getX11Window();

        /**
         * Overriden show() method ensures we stay on bottom
         * when window is "stuck", window border state != visible.
         */
        void show();

        /**
         * Overriden hide() method.
         */
        void hide();

        /**
         * Overriden draw() method ensures we have a transparent
         * window with SettingsButton visible on mouse hover.
         */
        void draw();

        /**
         * Overriden resize() method ensures we remember window
         * position & size on restarts.
         *
         * Adjusts clickable settings button position & its Input
         * Shape Region to the new top-right location.
         */
        void resize(const int xPos, const int yPos,
            const int width, const int height);

        /**
         * Getter for the settings button hover state.
         */
        bool isSettingsButtonHovered(const QPoint pos);

        /**
         * Getter for the settings button press state.
         */
        bool isSettingsButtonPressed();

        /**
         * Setter for the settings button press state.
         */
        void setSettingsButtonPressed(const bool clicked);

        /**
         * Setter for settings button visibility state.
         */
        void setSettingsButtonVisibility(const bool visibility);

        /**
         * Switch between window border state where titlebar &
         * border displayed or not.
         */
        void onSettingsButtonClicked();

        /**
         * This method updates the clocks time string for draw().
         */
        void setClockDateTime();

        /**
         * Main X11 event cycle Handler.
         */
        void run();

    private:
        // Members.
        Window mX11Window = None;
        XftFont* mFont = nullptr;

        Clock::time_point mClickStart { };
        Clock::time_point mClickEnd { };

        bool mSettingsButtonVisible = false;
        bool mSettingsButtonClicked = false;
        string mTimerPreviousMinute = "";

        Atom mDeleteMessage { };

        /**
         * Create a new X11 window with appropriate decorations.
         */
        Window createX11Window();

        /**
         * Determine centered position on screen for first
         * time widget is run.
         */
        void centerWindowOnFirstRun();

        /**
         * Adjust window positioning when unsticking window
         * & using xfwm4 window manager.
         */
        void adjustXfwm4WindowPosWhenPinned();

        /**
         * This method sets StickyWindows internal x11 window.
         */
        void setX11Window(const Window window);

        /**
         * Main X11 Event handler.
         */
        bool handleX11EventQueue();

        /**
         * Timer callback to detect settings button clicks.
         */
        void cursorWatcherThread();

        /**
         * Getter for current time.
         */
        string getCurrentTime();

        /**
         * Getter for current minute.
         */
        string getCurrentMinute();

        /**
         * Helper to display leading 0's for Hour & minute.
         */
        string addLeadZeroToNN(const string NN);

        /**
         * This method returns pixel width of a text string.
         */
        int getStringPixelWidth(const QString textString);

        /**
         * This method returns pixel height of a text string.
         */
        int getStringPixelHeight(const QString textString);

        /**
         * This method saves the window workspace when changed.
         */
        void onPropertyNotify(const XPropertyEvent& event);
};
