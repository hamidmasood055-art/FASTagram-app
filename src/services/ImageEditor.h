#ifndef IMAGEEDITOR_H
#define IMAGEEDITOR_H

#include "raylib.h"
#include "core/Picture.h"
#include "core/ValidationException.h"
#include "services/BlurFilter.h"
#include "services/BrightnessFilter.h"
#include "services/ContrastFilter.h"
#include "services/Filter.h"
#include "services/GrayscaleFilter.h"

// The picture editor of the New post screen (C3, C4). It works on its own
// deep copy of the picked picture, so the original is never changed and
// Cancel costs nothing. Steps: square crop (with a movable position), scale
// to the output size, then the filters in order. The preview is a small copy
// so the sliders feel instant; result() is the full-size picture.
class ImageEditor {
public:
    static const int OUTPUT_SIZE = 720;    // posted pictures are 720 x 720 (handbook: at most 1080)
    static const int PREVIEW_SIZE = 300;

private:
    Picture source;         // the picked picture, unchanged
    Picture cropped;        // square crop at OUTPUT_SIZE
    Picture previewBase;    // the same crop at PREVIEW_SIZE
    float cropPosition;     // 0 = left/top edge, 0.5 = centre, 1 = right/bottom edge
    GrayscaleFilter grayscale;
    BrightnessFilter brightness;
    ContrastFilter contrast;
    BlurFilter blur;

    // The filters run in this order (stacked).
    void applyFilters(Picture& picture) const {
        const Filter* order[4] = { &grayscale, &brightness, &contrast, &blur };
        for (int i = 0; i < 4; i++)
            if (order[i]->isActive()) (*order[i])(picture);
    }

    void recrop() {
        if (source.isEmpty()) return;
        Picture square = cropSquare(source, cropPosition);
        cropped = scaled(square, OUTPUT_SIZE);
        previewBase = scaled(square, PREVIEW_SIZE);
    }

public:
    ImageEditor() : cropPosition(0.5f) {}

    // The largest square of the picture; position slides it along the long side.
    static Picture cropSquare(const Picture& picture, float position) {
        int side = picture.getWidth() < picture.getHeight() ? picture.getWidth() : picture.getHeight();
        int offsetX = (int)((picture.getWidth() - side) * position + 0.5f);
        int offsetY = (int)((picture.getHeight() - side) * position + 0.5f);
        Picture square(side, side);
        for (int y = 0; y < side; y++)
            for (int x = 0; x < side; x++) square.setPixel(x, y, picture.getPixel(x + offsetX, y + offsetY));
        return square;
    }

    // A copy resized to side x side (raylib's resize; the source is not changed).
    static Picture scaled(const Picture& picture, int side) {
        if (picture.getWidth() == side && picture.getHeight() == side) return picture;
        Image image = picture.toImage();
        ImageResize(&image, side, side);
        Picture result(image);
        UnloadImage(image);
        return result;
    }

    void open(const Picture& picture) {
        if (picture.isEmpty()) throw ValidationException("That picture is empty");
        source = picture;   // copy assignment: our own pixels
        cropPosition = 0.5f;
        grayscale.setStrength(0.0f);
        brightness.setStrength(0.0f);
        contrast.setStrength(0.0f);
        blur.setStrength(0.0f);
        recrop();
    }

    void clear() {
        source = Picture();
        cropped = Picture();
        previewBase = Picture();
    }

    bool hasPicture() const { return !source.isEmpty(); }
    bool isSquare() const { return source.getWidth() == source.getHeight(); }

    // Setters return *this, so the editor can be set up in one chained line (method chaining):
    // editor.setGrayscale(1.0f).setBrightness(0.2f).setBlur(0.1f);
    ImageEditor& setCropPosition(float position) {
        cropPosition = position < 0.0f ? 0.0f : (position > 1.0f ? 1.0f : position);
        recrop();
        return *this;
    }
    ImageEditor& setGrayscale(float strength) { grayscale.setStrength(strength); return *this; }
    ImageEditor& setBrightness(float strength) { brightness.setStrength(strength); return *this; }
    ImageEditor& setContrast(float strength) { contrast.setStrength(strength); return *this; }
    ImageEditor& setBlur(float strength) { blur.setStrength(strength); return *this; }

    float getCropPosition() const { return cropPosition; }
    float getGrayscale() const { return grayscale.getStrength(); }
    float getBrightness() const { return brightness.getStrength(); }
    float getContrast() const { return contrast.getStrength(); }
    float getBlur() const { return blur.getStrength(); }

    // Copies, then filters: the stored pictures are never changed by a preview.
    Picture preview() const {
        Picture picture = previewBase;
        applyFilters(picture);
        return picture;
    }

    Picture result() const {
        if (!hasPicture()) throw ValidationException("Choose a picture first");
        Picture picture = cropped;
        applyFilters(picture);
        return picture;
    }
};

#endif
