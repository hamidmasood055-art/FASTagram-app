#ifndef IMAGESTORE_H
#define IMAGESTORE_H

#include <string>
#include "raylib.h"
#include "core/AppException.h"
#include "core/Picture.h"
#include "core/TextureSource.h"
#include "services/ChatManager.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/StoryManager.h"
#include "services/UserManager.h"

// The one store of pictures (C2). It owns every picture shown on screen
// (as a raylib texture in graphics memory) and hands them out by name, so
// no picture is loaded twice. Opening, saving and deleting picture files go
// through FileManager. Posts, photo messages and stories only store file names; drawing code asks
// find(name) through the TextureSource interface.
// Textures need the window: load after InitWindow, call unloadAll() before CloseWindow.
class ImageStore : public TextureSource {
private:
    FileManager& files;
    std::string* names;     // owned arrays, kept side by side
    Texture2D* textures;
    bool* missing;          // the file could not be loaded: drawn as a grey panel, not retried
    int count;
    int capacity;
    int syncedVersion;      // PostManager version last checked (-1 = never)
    int syncedUsersVersion; // UserManager version last checked for avatars (-1 = never)
    int syncedChatsVersion; // ChatManager version last checked for chat photos (-1 = never)
    int syncedStoriesVersion; // StoryManager version last checked for story pictures (-1 = never)

    int indexOf(const std::string& name) const {
        for (int i = 0; i < count; i++)
            if (names[i] == name) return i;
        return -1;
    }

    void grow() {
        int newCapacity = capacity * 2;
        std::string* biggerNames = new std::string[newCapacity];
        Texture2D* biggerTextures = new Texture2D[newCapacity];
        bool* biggerMissing = new bool[newCapacity];
        for (int i = 0; i < count; i++) {
            biggerNames[i] = names[i];
            biggerTextures[i] = textures[i];
            biggerMissing[i] = missing[i];
        }
        delete[] names;
        delete[] textures;
        delete[] missing;
        names = biggerNames;
        textures = biggerTextures;
        missing = biggerMissing;
        capacity = newCapacity;
    }

    void addEntry(const std::string& name, Texture2D texture, bool isMissing) {
        if (count == capacity) grow();
        names[count] = name;
        textures[count] = texture;
        missing[count] = isMissing;
        count++;
    }

    static Texture2D toTexture(const Picture& picture) {
        Image image = picture.toImage();
        Texture2D texture = LoadTextureFromImage(image);
        UnloadImage(image);
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);   // smooth when drawn smaller or larger
        return texture;
    }

public:
    explicit ImageStore(FileManager& fileManager)
        : files(fileManager), names(new std::string[16]), textures(new Texture2D[16]), missing(new bool[16]),
          count(0), capacity(16), syncedVersion(-1), syncedUsersVersion(-1), syncedChatsVersion(-1),
          syncedStoriesVersion(-1) {}

    ImageStore(const ImageStore&) = delete;
    ImageStore& operator=(const ImageStore&) = delete;

    // Frees the arrays only: the textures must already be gone (unloadAll), because
    // this runs after the window has closed.
    ~ImageStore() {
        delete[] names;
        delete[] textures;
        delete[] missing;
    }

    // ----- TextureSource -----
    const Texture2D* find(const std::string& name) const override {
        int index = indexOf(name);
        if (index < 0 || missing[index]) return nullptr;
        return &textures[index];
    }

    int size() const { return count; }

    // Loads a post picture from resources/images/posts if it is not loaded yet.
    void ensureLoaded(const std::string& fileName) {
        if (indexOf(fileName) >= 0) return;
        try {
            addEntry(fileName, toTexture(files.loadPostImage(fileName)), false);
        } catch (const AppException& e) {
            TraceLog(LOG_WARNING, "FASTagram: %s", e.what());
            addEntry(fileName, Texture2D{ 0, 0, 0, 0, 0 }, true);
        }
    }

    // Loads the pictures of every post (only when the posts changed).
    void syncWith(const PostManager& posts) {
        if (syncedVersion == posts.getVersion()) return;
        for (int i = 0; i < posts.size(); i++)
            for (int k = 0; k < posts.at(i).imageCount(); k++) ensureLoaded(posts.at(i).imageAt(k));
        syncedVersion = posts.getVersion();
    }

    // Loads the pictures of every photo message (M2), only when the chats changed.
    void syncChats(const ChatManager& chats) {
        if (syncedChatsVersion == chats.getVersion()) return;
        for (int i = 0; i < chats.size(); i++)
            for (int m = 0; m < chats.at(i).messageCount(); m++)
                if (!chats.at(i).messageAt(m).imageName().empty()) ensureLoaded(chats.at(i).messageAt(m).imageName());
        syncedChatsVersion = chats.getVersion();
    }

    // Loads the picture of every story (S2), only when the stories changed.
    void syncStories(const StoryManager& stories) {
        if (syncedStoriesVersion == stories.getVersion()) return;
        for (int i = 0; i < stories.size(); i++) ensureLoaded(stories.at(i).getImageName());
        syncedStoriesVersion = stories.getVersion();
    }

    // Loads an avatar picture (A4) and cuts it round, so it draws as a circle everywhere.
    void ensureAvatarLoaded(const std::string& fileName) {
        if (indexOf(fileName) >= 0) return;
        try {
            Picture round = files.loadPostImage(fileName);
            round.cutToCircle();
            addEntry(fileName, toTexture(round), false);
        } catch (const AppException& e) {
            TraceLog(LOG_WARNING, "FASTagram: %s", e.what());
            addEntry(fileName, Texture2D{ 0, 0, 0, 0, 0 }, true);
        }
    }

    // Loads every account's avatar (only when the accounts changed).
    void syncAvatars(const UserManager& users) {
        if (syncedUsersVersion == users.getVersion()) return;
        for (int i = 0; i < users.size(); i++)
            if (!users.at(i).getAvatar().empty()) ensureAvatarLoaded(users.at(i).getAvatar());
        syncedUsersVersion = users.getVersion();
    }

    // Shows a picture under a name (used for the editor preview); replaces an older one.
    void setPicture(const std::string& name, const Picture& picture) {
        int index = indexOf(name);
        if (index >= 0) {
            if (!missing[index]) UnloadTexture(textures[index]);
            textures[index] = toTexture(picture);
            missing[index] = false;
            return;
        }
        addEntry(name, toTexture(picture), false);
    }

    // B1: the current frame of a video, under the video's name. The texture stays; only its
    // pixels are replaced, so playing needs no new graphics memory.
    void showFrame(const std::string& name, const unsigned char* pixels, int width, int height) {
        int index = indexOf(name);
        if (index >= 0 && !missing[index]) {
            UpdateTexture(textures[index], pixels);
            return;
        }
        Image image = { const_cast<unsigned char*>(pixels), width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
        addEntry(name, LoadTextureFromImage(image), false);   // copies the pixels
        SetTextureFilter(textures[count - 1], TEXTURE_FILTER_BILINEAR);
    }

    // Removes a picture from the store (graphics memory freed).
    void forget(const std::string& name) {
        int index = indexOf(name);
        if (index < 0) return;
        if (!missing[index]) UnloadTexture(textures[index]);
        for (int i = index; i < count - 1; i++) {
            names[i] = names[i + 1];
            textures[i] = textures[i + 1];
            missing[i] = missing[i + 1];
        }
        count--;
    }

    void unloadAll() {
        for (int i = 0; i < count; i++)
            if (!missing[i]) UnloadTexture(textures[i]);
        count = 0;
        syncedVersion = -1;
        syncedUsersVersion = -1;
        syncedChatsVersion = -1;
        syncedStoriesVersion = -1;
    }

    // ----- picture files, through FileManager -----
    Picture openPicture(const std::string& path) const { return files.loadPicture(path); }

    // Saves a new post picture and shows it at once; returns its file name.
    std::string savePostPicture(const Picture& picture) {
        std::string name = files.savePostImage(picture);
        setPicture(name, picture);
        return name;
    }

    // Saves a new avatar picture (square) and shows it round at once; returns its file name.
    std::string saveAvatarPicture(const Picture& picture) {
        std::string name = files.savePostImage(picture);
        Picture round = picture;
        round.cutToCircle();
        setPicture(name, round);
        return name;
    }

    void deletePostPicture(const std::string& fileName) {
        forget(fileName);
        files.deletePostImage(fileName);
    }

    // Paths of the sample pictures people can choose from (the app image folder).
    int listLibrary(std::string* out, int max) const { return files.listPictures(FileManager::libraryFolder(), out, max); }
};

#endif
