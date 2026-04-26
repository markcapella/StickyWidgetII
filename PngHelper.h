
#pragma once

/**
 * Minimally wrap a PNG file with x11 accessors.
 *
 */
class PngHelper {

    public:
        PngHelper(const vector<string>& pngFileNames);
        ~PngHelper();

        /**
         * Public class getters.
         */
        int getWidth();
        int getHeight();
        int getColorType();
        int getBitDepth();

        /**
         * Return data suitable to load _NET_WM_ICON property.
         */
        vector<unsigned long> getPngData();

        /**
         * Public helpers to return wrapper status.
         */
        bool hasErrorStatus();
        string errorStatus();

    private:
        // Members.
        vector<string> mPngName;

        png_structp mPngReadStruct { };
        png_infop mPngInfoStruct { };

        png_uint_32 mWidth = 0;
        png_uint_32 mHeight = 0;
        int mColorType = 0;
        int mBitDepth = 0;

        vector<unsigned long> mPngData;

        string mErrorStatus = "";

        /**
         * This method returns the first png file found to
         * actually exist from a list of candidate names.
         */
        FILE* getFileFromList(const vector<string>&
            pngFileNames);
};
