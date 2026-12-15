#ifndef VIDEOPOST_H
#define VIDEOPOST_H

#include "models/Post.h"

// B1: a short video. The post stores two file names: the video and its cover (the first frame,
// saved as an ordinary picture), so grids, shared posts and stored pictures work as for a photo.
// While the video plays, its current frame is a texture under the video's name (VideoPlayer
// puts it there); the post only asks for that texture and shows the cover when there is none.
class VideoPost : public Post {
    friend class PostFactory;

private:
    std::string video;   // file name in resources/videos/posts
    std::string cover;   // file name in resources/images/posts

    VideoPost() : Post() {}

    void setFiles(const std::string& videoName, const std::string& coverName) {
        require(!videoName.empty(), "A video post needs a video");
        require(!coverName.empty(), "A video post needs a cover picture");
        require(videoName.length() <= 120 && coverName.length() <= 120, "Video name is too long");
        video = videoName;
        cover = coverName;
    }

protected:
    float bodyHeight(float width) const override { return width; }   // square, like a photo

    void drawBody(const DrawContext& context, Rectangle body) const override {
        bool playing = !context.isCompact() && context.texture(video) != nullptr;
        context.drawPicture(playing ? video : cover, body);
        if (!playing) DrawContext::drawPlaySign(body);
    }

public:
    static const unsigned char TAG = 8;

    VideoPost(int author, const std::string& videoFile, const std::string& coverFile, const std::string& text) : Post(author, text) {
        setFiles(videoFile, coverFile);
    }

    int imageCount() const override { return 1; }
    std::string imageAt(int index) const override {
        require(index == 0, "video cover index out of range");
        return cover;
    }
    std::string videoName() const override { return video; }
    unsigned char typeTag() const override { return TAG; }
    std::string kindLabel() const override { return "Video"; }

    void write(std::ostream& out) const override {
        Post::write(out);
        BinaryIO::writeString(out, video);
        BinaryIO::writeString(out, cover);
    }

    void read(std::istream& in) override {
        Post::read(in);
        std::string videoFile = BinaryIO::readString(in);
        std::string coverFile = BinaryIO::readString(in);
        setFiles(videoFile, coverFile);
    }
};

#endif
