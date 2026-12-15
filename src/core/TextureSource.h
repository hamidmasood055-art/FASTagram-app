#ifndef TEXTURESOURCE_H
#define TEXTURESOURCE_H

#include <string>
#include "raylib.h"

// Hands out loaded pictures by file name. ImageStore implements it (C2);
// models draw pictures through it without including any service header.
class TextureSource {
public:
    virtual ~TextureSource() {}
    // nullptr when the picture is not loaded.
    virtual const Texture2D* find(const std::string& imageName) const = 0;
};

#endif
