#ifndef VIDEODECODER_H
#define VIDEODECODER_H

#include <cstdio>
#include <cstring>
#include <string>
#include "pl_mpeg/pl_mpeg.h"
#include "core/Picture.h"
#include "core/ValidationException.h"

// B1: turns the bytes of a .mpg video into frames, with the pl_mpeg library (raylib cannot
// decode video). It knows nothing about windows or files: VideoPlayer gives it the bytes of
// the file and puts its frames on screen. The sound is left out. Plays round and round.
class VideoDecoder {
private:
    std::string bytes;       // the whole file, kept as long as the decoder reads it
    plm_t* decoder;          // owned
    plm_frame_t* next;       // the frame after the one shown (the decoder's own memory)
    double clock;            // seconds since the video started
    double seconds;          // its length
    unsigned char* pixels;   // owned: the frame shown now, 4 bytes a pixel
    int width;
    int height;

    void decodeNext() {
        next = plm_decode_video(decoder);
        if (next == nullptr) {   // the end: from the start again
            plm_rewind(decoder);
            clock = 0.0;
            next = plm_decode_video(decoder);
        }
    }

    void showNext() {
        plm_frame_to_rgba(next, pixels, width * 4);   // leaves the 4th byte (alpha) as it is: 255
        decodeNext();
    }

    void release() {
        if (decoder != nullptr) plm_destroy(decoder);
        delete[] pixels;
        decoder = nullptr;
        pixels = nullptr;
    }

public:
    static const int MAX_SIDE = 1280;
    static const int MAX_SECONDS = 60;   // "short video posts"

    // Throws ValidationException with a message for the form if it is not a short .mpg video.
    explicit VideoDecoder(const std::string& fileBytes)
        : bytes(fileBytes), decoder(nullptr), next(nullptr), clock(0.0), seconds(0.0), pixels(nullptr), width(0), height(0) {
        try {
            decoder = plm_create_with_memory(reinterpret_cast<unsigned char*>(&bytes[0]), bytes.length(), 0);
            if (decoder == nullptr || !plm_probe(decoder, bytes.length()) || plm_get_num_video_streams(decoder) < 1)
                throw ValidationException("That is not an MPEG-1 video (.mpg)");
            plm_set_audio_enabled(decoder, 0);
            width = plm_get_width(decoder);
            height = plm_get_height(decoder);
            seconds = plm_get_duration(decoder);
            if (width < 1 || height < 1 || width > MAX_SIDE || height > MAX_SIDE)
                throw ValidationException("A video can be at most 1280 x 1280 pixels");
            if (seconds > MAX_SECONDS) throw ValidationException("A video can be at most 60 seconds long");
            pixels = new unsigned char[width * height * 4];
            std::memset(pixels, 255, width * height * 4);
            next = plm_decode_video(decoder);
            if (next == nullptr) throw ValidationException("That video has no frames");
            showNext();
        } catch (...) {
            release();   // the destructor does not run when a constructor throws
            throw;
        }
    }

    VideoDecoder(const VideoDecoder&) = delete;
    VideoDecoder& operator=(const VideoDecoder&) = delete;

    ~VideoDecoder() { release(); }

    int getWidth() const { return width; }
    int getHeight() const { return height; }
    double getSeconds() const { return seconds; }
    const unsigned char* getPixels() const { return pixels; }

    // Moves on by this much time; true if a new frame is ready to be shown.
    bool advance(double passed) {
        if (passed > 0.25) passed = 0.25;   // after a pause of the program, do not race to catch up
        clock += passed;
        bool changed = false;
        while (next != nullptr && next->time <= clock) {
            showNext();
            changed = true;
        }
        return changed;
    }

    // The frame shown now as a picture (the first one is a video post's cover).
    Picture frame() const {
        Image image = { pixels, width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
        return Picture(image);   // copies the pixels
    }
};

#endif
