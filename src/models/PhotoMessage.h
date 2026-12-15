#ifndef PHOTOMESSAGE_H
#define PHOTOMESSAGE_H

#include <string>
#include "core/BinaryIO.h"
#include "models/Message.h"

// A message that is one picture (M2). Like a photo post it stores only the picture's
// file name (in resources/images/posts); ImageStore loads the picture.
class PhotoMessage : public Message {
    friend class MessageFactory;

private:
    std::string image;

    static const int SIDE = 200;   // the picture is drawn as a square of at most this size

    PhotoMessage() : Message() {}

    void setImage(const std::string& fileName) {
        require(!fileName.empty(), "Choose a picture first");
        image = fileName;
    }

protected:
    float contentWidth(float widest) const override { return widest < SIDE ? widest : (float)SIDE; }
    float contentHeight(float width) const override { return width; }

    void drawContent(const DrawContext& context, Rectangle inner, bool mine) const override {
        (void)mine;
        context.drawPicture(image, inner);
    }

public:
    static const unsigned char TAG = 2;

    PhotoMessage(int chat, int sender, const std::string& fileName) : Message(chat, sender) {
        setImage(fileName);
        takeId();
    }

    unsigned char typeTag() const override { return TAG; }
    std::string summary() const override { return "Photo"; }
    std::string imageName() const override { return image; }

    void write(std::ostream& out) const override {
        Message::write(out);
        BinaryIO::writeString(out, image);
    }

    void read(std::istream& in) override {
        Message::read(in);
        setImage(BinaryIO::readString(in));
    }
};

#endif
