#ifndef PICTURE_H
#define PICTURE_H

#include <cstring>
#include "raylib.h"
#include "core/ValidationException.h"

// A picture's pixels in memory: width * height * 4 bytes (red, green, blue, alpha).
// The crop and filters (C3, C4) work on copies of it, so it follows the
// rule of three: copies duplicate the pixels, the destructor releases them.
class Picture {
private:
    unsigned char* pixels;   // owned: new[] here, delete[] in the destructor
    int width;
    int height;

    int byteCount() const { return width * height * 4; }

    int indexOf(int x, int y) const {
        if (x < 0 || y < 0 || x >= width || y >= height) throw ValidationException("pixel outside the picture");
        return (y * width + x) * 4;
    }

public:
    Picture() : pixels(nullptr), width(0), height(0) {}

    Picture(int w, int h) : pixels(nullptr), width(w), height(h) {
        if (w <= 0 || h <= 0) throw ValidationException("picture size must be positive");
        pixels = new unsigned char[byteCount()];
        std::memset(pixels, 0, byteCount());
    }

    // Copies the pixels out of a raylib Image (any format).
    explicit Picture(const Image& image) : pixels(nullptr), width(0), height(0) {
        if (image.data == nullptr || image.width <= 0 || image.height <= 0)
            throw ValidationException("empty image");
        Image rgba = ImageCopy(image);
        ImageFormat(&rgba, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        width = rgba.width;
        height = rgba.height;
        pixels = new unsigned char[byteCount()];
        std::memcpy(pixels, rgba.data, byteCount());
        UnloadImage(rgba);
    }

    Picture(const Picture& other) : pixels(nullptr), width(other.width), height(other.height) {
        if (other.pixels != nullptr) {
            pixels = new unsigned char[byteCount()];
            std::memcpy(pixels, other.pixels, byteCount());
        }
    }

    Picture& operator=(const Picture& other) {
        if (this != &other) {
            unsigned char* copy = nullptr;   // allocate first, so a failure leaves us unchanged
            if (other.pixels != nullptr) {
                copy = new unsigned char[other.width * other.height * 4];
                std::memcpy(copy, other.pixels, other.width * other.height * 4);
            }
            delete[] pixels;
            pixels = copy;
            width = other.width;
            height = other.height;
        }
        return *this;
    }

    ~Picture() { delete[] pixels; }

    int getWidth() const { return width; }
    int getHeight() const { return height; }
    bool isEmpty() const { return pixels == nullptr; }

    Color getPixel(int x, int y) const {
        int i = indexOf(x, y);
        return Color{ pixels[i], pixels[i + 1], pixels[i + 2], pixels[i + 3] };
    }

    void setPixel(int x, int y, Color c) {
        int i = indexOf(x, y);
        pixels[i] = c.r;
        pixels[i + 1] = c.g;
        pixels[i + 2] = c.b;
        pixels[i + 3] = c.a;
    }

    // Makes every pixel outside the circle that fits in the picture see-through,
    // so a square avatar draws as a round one.
    void cutToCircle() {
        float middleX = width / 2.0f;
        float middleY = height / 2.0f;
        float radius = (width < height ? width : height) / 2.0f;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                float dx = x + 0.5f - middleX;
                float dy = y + 0.5f - middleY;
                if (dx * dx + dy * dy > radius * radius) pixels[indexOf(x, y) + 3] = 0;
            }
        }
    }

    // A new raylib Image holding a copy of the pixels. The caller must UnloadImage() it.
    Image toImage() const {
        Image image;
        image.data = nullptr;
        image.width = width;
        image.height = height;
        image.mipmaps = 1;
        image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        if (pixels != nullptr) {
            image.data = MemAlloc(byteCount());
            std::memcpy(image.data, pixels, byteCount());
        }
        return image;
    }
};

#endif
