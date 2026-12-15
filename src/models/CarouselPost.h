#ifndef CAROUSELPOST_H
#define CAROUSELPOST_H

#include "models/Post.h"

// P3: two to five pictures with arrows and position dots. The post owns its
// picture list, counts it itself and pages through it with operator[];
// no screen ever reaches the list directly.
class CarouselPost : public Post {
    friend class PostFactory;

public:
    static const unsigned char TAG = 3;
    static const int MIN_IMAGES = 2;
    static const int MAX_IMAGES = 5;

private:
    std::string images[MAX_IMAGES];
    int pictureCount;
    int page;   // the picture being shown (not saved)

    CarouselPost() : Post(), pictureCount(0), page(0) {}

    void setImages(const std::string* names, int howMany) {
        require(howMany >= MIN_IMAGES, "A carousel needs at least 2 pictures");
        require(howMany <= MAX_IMAGES, "A carousel can have at most 5 pictures");
        for (int i = 0; i < howMany; i++) require(!names[i].empty(), "A carousel picture has no name");
        for (int i = 0; i < howMany; i++) images[i] = names[i];
        pictureCount = howMany;
        page = 0;
    }

protected:
    float bodyHeight(float width) const override { return width; }

    void drawBody(const DrawContext& context, Rectangle body) const override {
        context.drawPicture((*this)[page], body);
        const Theme& theme = Theme::get();
        // position dots
        float dotsWidth = pictureCount * 14.0f;
        for (int i = 0; i < pictureCount; i++)
            DrawCircleV(Vector2{ body.x + (body.width - dotsWidth) / 2.0f + i * 14.0f + 7.0f, body.y + body.height - 16.0f }, 4.0f,
                        i == page ? theme.getAccent() : Fade(WHITE, 0.8f));
        // arrows where there is somewhere to go
        if (page > 0) DrawText("<", (int)body.x + 14, (int)(body.y + body.height / 2.0f - 14.0f), 28, Fade(WHITE, 0.9f));
        if (page < pictureCount - 1) DrawText(">", (int)(body.x + body.width - 30.0f), (int)(body.y + body.height / 2.0f - 14.0f), 28, Fade(WHITE, 0.9f));
        std::string position = std::to_string(page + 1) + "/" + std::to_string(pictureCount);
        DrawText(position.c_str(), (int)(body.x + body.width - 44.0f), (int)body.y + 10, Theme::FONT_SMALL, Fade(WHITE, 0.9f));
    }

public:
    CarouselPost(int author, const std::string* names, int howMany, const std::string& text)
        : Post(author, text), pictureCount(0), page(0) {
        setImages(names, howMany);
    }

    int size() const { return pictureCount; }

    const std::string& operator[](int index) const {
        if (index < 0 || index >= pictureCount) throw ValidationException("carousel picture index out of range");
        return images[index];
    }

    unsigned char typeTag() const override { return TAG; }
    std::string kindLabel() const override { return "Carousel"; }
    int imageCount() const override { return pictureCount; }
    std::string imageAt(int index) const override { return (*this)[index]; }

    int pageCount() const override { return pictureCount; }
    int currentPage() const override { return page; }
    void showPage(int newPage) override {
        if (newPage < 0) newPage = 0;
        if (newPage >= pictureCount) newPage = pictureCount - 1;
        page = newPage;
    }

    void write(std::ostream& out) const override {
        Post::write(out);
        BinaryIO::writeInt(out, pictureCount);
        for (int i = 0; i < pictureCount; i++) BinaryIO::writeString(out, images[i]);
    }

    void read(std::istream& in) override {
        Post::read(in);
        int howMany = BinaryIO::readInt(in);
        require(howMany >= MIN_IMAGES && howMany <= MAX_IMAGES, "carousel has a bad picture count");
        std::string names[MAX_IMAGES];
        for (int i = 0; i < howMany; i++) names[i] = BinaryIO::readString(in);
        setImages(names, howMany);
    }
};

#endif
