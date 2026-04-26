
#pragma once

/**
 * SettingsHelper provides a permanant keyed values
 * store for user preferences in a file tied to appName.
 *
 */
class SettingsHelper {

    public:
        SettingsHelper(const QString appName);

        /**
         * Getters for window minimum Width & Height.
         */
        double getWindowMinimumWidth();
        double getWindowMinimumHeight();

        /**
         * Setters for window minimum Width & Height.
         */
        void setWindowMinimumWidth(const double w);
        void setWindowMinimumHeight(const double h);

        /**
         * Getter & setters for canvas offset x & y in window.
         */
        double getCanvasXPos();
        double getCanvasYPos();

        void setCanvasXPos(const double pos);
        void setCanvasYPos(const double pos);

        /**
         * Getters for window workspace, x & y, w & h.
         */
        long getWindowWorkspace();
        double getWindowXPos();
        double getWindowYPos();
        double getWindowWidth();
        double getWindowHeight();

        /**
         * Setters for window workspace, x & y, w & h.
         */
        void setWindowWorkspace(const long workspace);
        void setWindowXPos(const int xPos);
        void setWindowYPos(const int yPos);
        void setWindowWidth(const int width);
        void setWindowHeight(const int height);

        /**
         * Getters & setters of window border & title
         * visibility state & attributes.
         */
        bool isWindowPinned();
        void setWindowPinned(const bool pinState);

    private:
        // Members.
        QString mSettingsApp = "";
        bool mBorderVisible = false;

        /**
         * Helper to return a new QSettings object for pref
         * access based on our appName.
         */
        QSettings* getQSettings();

        /**
         * Helper to return a QSettings filename from appName.
         */
        QString getQSettingsFile();
};
