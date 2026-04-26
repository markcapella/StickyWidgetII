
#include "Global.h"

/**
 * Minimally wrap a PNG file with x11 accessors.
 *
 */
PngHelper::PngHelper(const vector<string>& pngFileNames) {

    // Wrap first file found to exist from
    // supplied candidate list.
    FILE* pngFile = getFileFromList(pngFileNames);
    if (!pngFile) {
        mErrorStatus = "No candidate PNG files exist.";
        return;
    }

    png_init_io(mPngReadStruct, pngFile);
    png_set_sig_bytes(mPngReadStruct, 8);
    png_read_info(mPngReadStruct, mPngInfoStruct);

    mWidth = png_get_image_width(mPngReadStruct,
        mPngInfoStruct);
    mHeight = png_get_image_height(mPngReadStruct,
        mPngInfoStruct);
    mColorType = png_get_color_type(mPngReadStruct,
        mPngInfoStruct);
    mBitDepth = png_get_bit_depth(mPngReadStruct,
        mPngInfoStruct);

    // Set up transformations for a consistent
    // RGBA 8-bit format.
    if (mBitDepth == 16) {
        png_set_strip_16(mPngReadStruct);
    }

    if (mColorType == PNG_COLOR_TYPE_PALETTE) {
        png_set_palette_to_rgb(mPngReadStruct);
    }

    if (mColorType == PNG_COLOR_TYPE_GRAY &&
        mBitDepth < 8) {
        png_set_expand_gray_1_2_4_to_8(
        mPngReadStruct);
    }

    if (png_get_valid(mPngReadStruct,
        mPngInfoStruct, PNG_INFO_tRNS)) {
        png_set_tRNS_to_alpha(mPngReadStruct);
    }

    if (mColorType == PNG_COLOR_TYPE_RGB ||
        mColorType == PNG_COLOR_TYPE_GRAY ||
        mColorType == PNG_COLOR_TYPE_PALETTE) {
        png_set_filler(mPngReadStruct, 0xFF,
            PNG_FILLER_AFTER);
    }

    if (mColorType == PNG_COLOR_TYPE_GRAY ||
        mColorType == PNG_COLOR_TYPE_GRAY_ALPHA) {
        png_set_gray_to_rgb(mPngReadStruct);
    }

    // First two values are array w/h.
    mPngData.push_back(getWidth());
    mPngData.push_back(getHeight());

    // Update libpng info, then get Png rowbytes.
    png_read_update_info(mPngReadStruct, mPngInfoStruct);
    const png_uint_32 rowBytes = png_get_rowbytes(mPngReadStruct,
        mPngInfoStruct);

    // Copy the PNG data into the Icon.
    vector<png_byte> r(rowBytes);
    for (png_uint_32 h = 0; h < getHeight(); ++h) {
        png_read_row(mPngReadStruct, r.data(), nullptr);
        for (png_uint_32 x = 0; x < rowBytes; x += 4) {
            const XRenderColor rcRGBA = { .red = r[x + 0],
                .green = r[x + 1], .blue = r[x + 2],
                .alpha = r[x + 3] };
            const unsigned long COLOR_PIXEL =
                (static_cast<unsigned long> (rcRGBA.alpha) << 24) |
                (static_cast<unsigned long> (rcRGBA.red)   << 16) |
                (static_cast<unsigned long> (rcRGBA.green) <<  8) |
                (static_cast<unsigned long> (rcRGBA.blue)  <<  0);
            mPngData.push_back(COLOR_PIXEL);
        }
    }

    // Cleanup, exit.
    png_read_end(mPngReadStruct, nullptr);
    png_destroy_read_struct(&mPngReadStruct, &mPngInfoStruct,
        nullptr);
    fclose(pngFile);
}

PngHelper::~PngHelper() {
}

/**
 * Public class getters.
 */
int PngHelper::getWidth() {
    return mWidth;
}

int PngHelper::getHeight() {
    return mHeight;
}

int PngHelper::getColorType() {
    return mColorType;
}

int PngHelper::getBitDepth() {
    return mBitDepth;
}

/**
 * Return data suitable to load _NET_WM_ICON property.
 */
vector<unsigned long> 
PngHelper::getPngData() {
    return mPngData;
}

/**
 * Public helpers to return wrapper status.
 */
bool PngHelper::hasErrorStatus() {
    return mErrorStatus != "";
}
string PngHelper::errorStatus() {
    return mErrorStatus;
}

/**
 * This method returns the first png file found to 
 * actually exist from a list of candidate names.
 */
FILE* PngHelper::getFileFromList(
    const vector<string>& pngFileNames) {

    for (const string &pngFileName : pngFileNames) {
        FILE* pngFile = fopen(pngFileName.c_str(), "rb");
        if (!pngFile) {
            continue;
        }

        //The PNG file is not a valid PNG file.
        png_byte pngFileHeader[8];
        fread(pngFileHeader, 1, 8, pngFile);
        if (png_sig_cmp(pngFileHeader, 0, 8)) {
            fclose(pngFile);
            continue;
        }

        // libpng can't be inited to handle the PNG file.
        mPngReadStruct = png_create_read_struct(
            PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
        if (!mPngReadStruct) {
            fclose(pngFile);
            continue;
        }

        // The PNG file cannot be opened by libpng.
        mPngInfoStruct = png_create_info_struct(
            mPngReadStruct);
        if (!mPngInfoStruct) {
            png_destroy_read_struct(&mPngReadStruct,
                nullptr, nullptr);
            fclose(pngFile);
            continue;
        }

        // The PNG file cannot be read by libpng.
        if (setjmp(png_jmpbuf(mPngReadStruct))) {
            png_destroy_read_struct(&mPngReadStruct,
                &mPngInfoStruct, nullptr);
            fclose(pngFile);
            continue;
        }

        // Success!
        return pngFile; // Open
    }

    // Default, fail.
    return nullptr;
}
