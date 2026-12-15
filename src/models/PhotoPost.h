#ifndef PHOTOPOST_H
#define PHOTOPOST_H

#include "models/Post.h"

// P1: one square picture with an optional caption.
class PhotoPost : public Post {
    friend class PostFactory;

private:
    std::string image;   // file name in resources/images/posts (ImageStore loads it)

    PhotoPost() : Post() {}

    void setImage(const std::string& name) {
        require(!name.empty(), "A photo post needs a picture");
        require(name.length() <= 120, "Picture name is too long");
        image = name;
    }

protected:
    float bodyHeight(float width) const override { return width; }   // square

    void drawBody(const DrawContext& context, Rectangle body) const override { context.drawPicture(image, body); }

public:
    static const unsigned char TAG = 1;

    PhotoPost(int author, const std::string& imageName, const std::string& text) : Post(author, text) {
        setImage(imageName);
    }

    const std::string& getImage() const { return image; }
    int imageCount() const override { return 1; }
    std::string imageAt(int index) const override {
        require(index == 0, "photo picture index out of range");
        return image;
    }
    unsigned char typeTag() const override { return TAG; }
    std::string kindLabel() const override { return "Photo"; }

    void write(std::ostream& out) const override {
        Post::write(out);
        BinaryIO::writeString(out, image);
    }

    void read(std::istream& in) override {
        Post::read(in);
        setImage(BinaryIO::readString(in));
    }
};

#endif
