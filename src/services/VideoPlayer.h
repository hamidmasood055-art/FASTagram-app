#ifndef VIDEOPLAYER_H
#define VIDEOPLAYER_H

#include <string>
#include "raylib.h"
#include "core/AppException.h"
#include "core/Picture.h"
#include "core/VideoDecoder.h"
#include "services/FileManager.h"
#include "services/ImageStore.h"

// B1: plays the one video that is on screen. Every frame the screen in front says which video
// it shows (keepPlaying); when nobody says so any more, the video stops and its memory goes.
// Each decoded frame becomes a texture in the ImageStore under the video's own name, so a
// VideoPost finds it like any picture and never knows about this class.
// Video files are opened, saved and deleted through FileManager.
class VideoPlayer {
private:
    FileManager& files;
    ImageStore& images;
    VideoDecoder* decoder;    // owned; nullptr when nothing plays
    std::string playing;      // the file name of the video that plays ("" = none)
    std::string wanted;       // what the screens asked for this frame
    bool wantedPaused;
    std::string broken;       // a file that could not be played is not tried again every frame

    void start(const std::string& name) {
        try {
            decoder = new VideoDecoder(files.loadPostVideo(name));
            playing = name;
            images.showFrame(playing, decoder->getPixels(), decoder->getWidth(), decoder->getHeight());
        } catch (const AppException& e) {
            TraceLog(LOG_WARNING, "FASTagram: %s", e.what());
            broken = name;
        }
    }

public:
    VideoPlayer(FileManager& fileManager, ImageStore& imageStore)
        : files(fileManager), images(imageStore), decoder(nullptr), playing(""), wanted(""), wantedPaused(false), broken("") {}

    VideoPlayer(const VideoPlayer&) = delete;
    VideoPlayer& operator=(const VideoPlayer&) = delete;

    ~VideoPlayer() { delete decoder; }

    // Called by a screen every frame it shows this video ("" = none).
    void keepPlaying(const std::string& name, bool paused = false) {
        wanted = name;
        wantedPaused = paused;
    }

    const std::string& nowPlaying() const { return playing; }

    // Once per frame, after the screens.
    void update(double seconds) {
        if (wanted != playing) {
            stop();
            if (!wanted.empty() && wanted != broken) start(wanted);
        } else if (decoder != nullptr && !wantedPaused && decoder->advance(seconds)) {
            images.showFrame(playing, decoder->getPixels(), decoder->getWidth(), decoder->getHeight());
        }
        wanted = "";   // it must be asked for again next frame
    }

    // Must be called before the window closes (the frame's texture goes).
    void stop() {
        if (decoder == nullptr) return;
        delete decoder;
        decoder = nullptr;
        images.forget(playing);
        playing = "";
    }

    // ----- video files -----

    // The cover of a video file anywhere on the computer; throws if it is not a short .mpg video.
    Picture firstFrame(const std::string& path) const { return VideoDecoder(files.loadVideo(path)).frame(); }

    // Copies a video file to the post videos; returns its new file name.
    std::string saveVideo(const std::string& path) { return files.savePostVideo(files.loadVideo(path)); }

    void deleteVideo(const std::string& fileName) {
        if (playing == fileName) stop();
        files.deletePostVideo(fileName);
    }

    // Paths of the sample videos people can choose from.
    int listLibrary(std::string* out, int max) const { return files.listVideos(FileManager::videoLibraryFolder(), out, max); }
};

#endif
