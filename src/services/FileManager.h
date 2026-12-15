#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/Config.h"
#include "core/FileException.h"
#include "core/Picture.h"
#include "core/Record.h"
#include "core/RecordFactory.h"
#include "core/RecordSink.h"
#include "core/TagIndex.h"
#include "core/Time.h"
#include "models/Account.h"

// The only class in the program that touches files (D1, D2).
// Every save goes to a temporary file first and then replaces the old one,
// so a crash while saving can never destroy the previous data.
// D4: it also owns the backup folder (<data folder>_backup, e.g. data_backup): makeBackup
// copies the data files and the post pictures and videos there, restoreBackup copies them back.
class FileManager {
private:
    std::string folder;   // the data folder, e.g. "data"

    static const int MAX_RECORD_SIZE = 50 * 1024 * 1024;
    static const int MAX_PICTURE_SIDE = 8000;
    static const int MAX_VIDEO_SIZE = 30 * 1024 * 1024;

    // A stored picture name must be a plain file name: never a path that leaves the folder.
    static void requireSafeName(const std::string& fileName) {
        if (fileName.empty() || fileName.find('/') != std::string::npos || fileName.find('\\') != std::string::npos
            || fileName.find("..") != std::string::npos)
            throw FileException("bad picture name: " + fileName);
    }

    std::string pathOf(const std::string& fileName) const { return folder + "/" + fileName; }

    static bool exists(const std::string& path) {
        std::ifstream test(path.c_str(), std::ios::binary);
        return test.is_open();
    }

    // If a save was interrupted after the old file was moved aside, put it back.
    static void recoverInterruptedSave(const std::string& path) {
        std::string backup = path + ".old";
        if (!exists(path) && exists(backup)) std::rename(backup.c_str(), path.c_str());
    }

    // old file -> .old, temp -> real name, then delete .old.
    // (std::rename on Windows will not overwrite, hence the three steps.)
    static void replaceFile(const std::string& tempPath, const std::string& path) {
        std::string backup = path + ".old";
        std::remove(backup.c_str());
        if (exists(path) && std::rename(path.c_str(), backup.c_str()) != 0) {
            std::remove(tempPath.c_str());
            throw FileException("could not replace " + path);
        }
        if (std::rename(tempPath.c_str(), path.c_str()) != 0) {
            std::rename(backup.c_str(), path.c_str());   // undo: the old data stays
            throw FileException("could not save " + path);
        }
        std::remove(backup.c_str());
    }

    // A damaged file is kept as <name>.damaged so the next save cannot overwrite it.
    static std::string setAside(const std::string& path) {
        std::string damaged = path + ".damaged";
        std::remove(damaged.c_str());
        std::rename(path.c_str(), damaged.c_str());
        return damaged;
    }

    // Every text file is saved the same safe way: temp file, then replace.
    void saveText(const std::string& fileName, const std::string& content) const {
        std::string path = pathOf(fileName);
        std::string tempPath = path + ".tmp";
        {
            std::ofstream out(tempPath.c_str(), std::ios::binary | std::ios::trunc);
            if (!out.is_open()) throw FileException("could not write " + tempPath);
            out << content;
            out.flush();
            if (!out) throw FileException("writing " + tempPath + " failed");
        }
        replaceFile(tempPath, path);
    }

    // Copies one file the safe way (temp file, then replace), so a failed copy leaves the old file.
    static void copyFile(const std::string& from, const std::string& to) {
        std::string bytes;
        {
            std::ifstream in(from.c_str(), std::ios::binary);
            if (!in.is_open()) throw FileException("could not read " + from);
            std::ostringstream all;
            all << in.rdbuf();   // an empty file reads as "" (the stream's fail flag is not used)
            bytes = all.str();
        }
        std::string tempPath = to + ".tmp";
        {
            std::ofstream out(tempPath.c_str(), std::ios::binary | std::ios::trunc);
            if (!out.is_open()) throw FileException("could not write " + tempPath);
            out.write(bytes.data(), (std::streamsize)bytes.length());
            out.flush();
            if (!out) {
                out.close();
                std::remove(tempPath.c_str());
                throw FileException("writing " + tempPath + " failed");
            }
        }
        replaceFile(tempPath, to);
    }

    static void makeFolder(const std::string& path) {
        if (!DirectoryExists(path.c_str()) && MakeDirectory(path.c_str()) != 0) throw FileException("could not create " + path);
    }

    // D4: copies every picture (or video, B1) of one folder that the other folder does not have yet.
    // Their names are never reused for other pixels, so a file already there is the same one.
    void copyMissingMedia(const std::string& fromFolder, const std::string& toFolder) const {
        if (!DirectoryExists(fromFolder.c_str())) return;
        makeFolder(toFolder);
        FilePathList list = LoadDirectoryFiles(fromFolder.c_str());
        try {
            for (unsigned int i = 0; i < list.count; i++) {
                std::string path = list.paths[i];
                if (!(isPictureFile(path) || isVideoFile(path)) || path.find(".tmp.") != std::string::npos) continue;
                std::string target = toFolder + "/" + GetFileName(path.c_str());
                if (!exists(target)) copyFile(path, target);
            }
        } catch (...) {
            UnloadDirectoryFiles(list);
            throw;
        }
        UnloadDirectoryFiles(list);
    }

    // The pictures or the videos of a folder (at most max paths go into out[]); returns how many.
    static int listMedia(const std::string& directory, bool videos, std::string* out, int max) {
        if (!DirectoryExists(directory.c_str())) return 0;
        FilePathList list = LoadDirectoryFiles(directory.c_str());
        int found = 0;
        for (unsigned int i = 0; i < list.count && found < max; i++) {
            std::string path = list.paths[i];
            if ((videos ? isVideoFile(path) : isPictureFile(path)) && path.find(".tmp.") == std::string::npos) {
                out[found] = path;
                found++;
            }
        }
        UnloadDirectoryFiles(list);
        return found;
    }

    static void deleteAll(Record** records, int count) {
        for (int i = 0; i < count; i++) delete records[i];
        delete[] records;
    }

    // Reads every record into a new[] array the caller owns. Throws on any damage.
    static Record** readAllRecords(std::istream& in, const RecordFactory& factory, int& count) {
        int expected = BinaryIO::readHeader(in);
        Record** records = new Record*[expected > 0 ? expected : 1];
        count = 0;
        try {
            for (int i = 0; i < expected; i++) {
                unsigned char tag = BinaryIO::readByte(in);
                int size = BinaryIO::readInt(in);
                if (size < 0 || size > MAX_RECORD_SIZE)
                    throw FileException("record " + std::to_string(i + 1) + " has an impossible size");

                std::string bytes(size, '\0');
                if (size > 0) in.read(&bytes[0], size);
                if (!in) throw FileException("file ends in the middle of record " + std::to_string(i + 1));

                Record* record = factory.create(tag);
                if (record == nullptr)
                    throw FileException("record " + std::to_string(i + 1) + " has unknown type tag " + std::to_string((int)tag));
                records[count] = record;
                count++;

                std::istringstream recordStream(bytes, std::ios::binary);
                record->read(recordStream);
                if (recordStream.peek() != EOF)
                    throw FileException("record " + std::to_string(i + 1) + " has extra bytes");
            }
            if (in.peek() != EOF) throw FileException("extra data after the last record");
        } catch (...) {
            deleteAll(records, count);
            throw;
        }
        return records;
    }

public:
    explicit FileManager(const std::string& dataFolder) : folder(dataFolder) {}

    FileManager(const FileManager&) = delete;
    FileManager& operator=(const FileManager&) = delete;

    const std::string& getFolder() const { return folder; }

    void ensureFolder() const {
        if (!DirectoryExists(folder.c_str()) && MakeDirectory(folder.c_str()) != 0)
            throw FileException("could not create the data folder " + folder);
    }

    bool fileExists(const std::string& fileName) const {
        recoverInterruptedSave(pathOf(fileName));
        return exists(pathOf(fileName));
    }

    // ---------- config.txt ----------

    bool hasConfig() const { return fileExists("config.txt"); }

    Config loadConfig() const {
        std::string path = pathOf("config.txt");
        recoverInterruptedSave(path);
        std::ifstream in(path.c_str());
        if (!in.is_open()) throw FileException("config.txt is missing");
        Config config;
        try {
            in >> config;
        } catch (const AppException& e) {
            in.close();
            std::string kept = setAside(path);
            throw FileException(std::string(e.what()) + ". The file was kept as " + kept
                                + " and default settings are used.");
        }
        return config;
    }

    void saveConfig(const Config& config) const {
        std::ostringstream text;
        text << config;
        saveText("config.txt", text.str());
    }

    // ---------- users_index.txt: "username rollnumber id" per line ----------

    void saveUsersIndex(const Account* const* accounts, int count) const {
        std::ostringstream text;
        for (int i = 0; i < count; i++) text << *accounts[i] << "\n";
        saveText("users_index.txt", text.str());
    }

    // ---------- export_<username>.txt (D5): a summary written on request ----------

    // The text is made by the caller (operator<< on a Profile). Returns the file's path.
    // Usernames hold only a-z, 0-9, '.' and '_', so the name is always a safe file name.
    std::string saveExport(const std::string& username, const std::string& text) const {
        std::string fileName = "export_" + username + ".txt";
        saveText(fileName, text);
        return pathOf(fileName);
    }

    // ---------- tags.txt: "#tag id id id" per line ----------

    void saveTagIndex(const TagIndex& index) const {
        std::ostringstream text;
        text << index;
        saveText("tags.txt", text.str());
    }

    // ---------- reports.txt (I5): one readable line per report (ReportManager makes the text) ----------

    // The whole file, or "" when there is none yet.
    std::string loadReportsText() const {
        std::string path = pathOf("reports.txt");
        recoverInterruptedSave(path);
        std::ifstream in(path.c_str(), std::ios::binary);
        if (!in.is_open()) return "";
        std::ostringstream text;
        text << in.rdbuf();
        return text.str();
    }

    void saveReportsText(const std::string& text) const { saveText("reports.txt", text); }

    // ---------- files that come with the program (fonts, the emoji list) ----------

    std::string loadResource(const std::string& path) const {
        std::ifstream in(path.c_str(), std::ios::binary);
        if (!in.is_open()) throw FileException(path + " is missing");
        std::ostringstream all;
        all << in.rdbuf();
        return all.str();
    }

    // ---------- pictures (C2) ----------
    // Post pictures live in resources/images/posts; sample pictures to choose from in resources/images/art.

    static const char* postImagesFolder() { return "resources/images/posts"; }
    static const char* libraryFolder() { return "resources/images/art"; }

    static bool isPictureFile(const std::string& path) { return IsFileExtension(path.c_str(), ".png;.jpg;.jpeg;.bmp"); }

    // Any picture file on the computer (a dropped file, a library picture).
    Picture loadPicture(const std::string& path) const {
        if (!isPictureFile(path)) throw FileException("Only PNG, JPG or BMP pictures can be used");
        if (!FileExists(path.c_str())) throw FileException("Picture not found: " + std::string(GetFileName(path.c_str())));
        Image image = LoadImage(path.c_str());
        if (image.data == nullptr) throw FileException("Could not read the picture " + std::string(GetFileName(path.c_str())));
        if (image.width > MAX_PICTURE_SIDE || image.height > MAX_PICTURE_SIDE) {
            UnloadImage(image);
            throw FileException("That picture is too large (at most 8000 x 8000 pixels)");
        }
        Picture picture(image);
        UnloadImage(image);
        return picture;
    }

    // A picture of a post, by the file name the post stores.
    Picture loadPostImage(const std::string& fileName) const {
        requireSafeName(fileName);
        return loadPicture(std::string(postImagesFolder()) + "/" + fileName);
    }

    // Saves a new post picture under a fresh name and returns that name (temp file + replace, like every save).
    std::string savePostImage(const Picture& picture) const {
        if (picture.isEmpty()) throw FileException("There is no picture to save");
        if (!DirectoryExists(postImagesFolder()) && MakeDirectory(postImagesFolder()) != 0)
            throw FileException("could not create " + std::string(postImagesFolder()));
        long long stamp = Time::now().getSeconds();
        std::string name;
        int n = 1;
        do {
            name = "post_" + std::to_string(stamp) + "_" + std::to_string(n) + ".png";
            n++;
        } while (exists(std::string(postImagesFolder()) + "/" + name));
        std::string path = std::string(postImagesFolder()) + "/" + name;
        std::string tempPath = path + ".tmp.png";
        Image image = picture.toImage();
        bool written = ExportImage(image, tempPath.c_str());
        UnloadImage(image);
        if (!written) {
            std::remove(tempPath.c_str());
            throw FileException("could not save the picture");
        }
        replaceFile(tempPath, path);
        return name;
    }

    void deletePostImage(const std::string& fileName) const {
        requireSafeName(fileName);
        std::remove((std::string(postImagesFolder()) + "/" + fileName).c_str());
    }

    // Fills out[] with up to max picture (or video) paths found in a folder; returns how many.
    int listPictures(const std::string& directory, std::string* out, int max) const { return listMedia(directory, false, out, max); }
    int listVideos(const std::string& directory, std::string* out, int max) const { return listMedia(directory, true, out, max); }

    // ---------- videos (B1) ----------
    // Post videos live in resources/videos/posts; sample videos to choose from in resources/videos/art.

    static const char* postVideosFolder() { return "resources/videos/posts"; }
    static const char* videoLibraryFolder() { return "resources/videos/art"; }

    static bool isVideoFile(const std::string& path) { return IsFileExtension(path.c_str(), ".mpg;.mpeg"); }

    // The bytes of any video file on the computer.
    std::string loadVideo(const std::string& path) const {
        if (!isVideoFile(path)) throw FileException("Only MPEG-1 videos (.mpg) can be used");
        std::ifstream in(path.c_str(), std::ios::binary | std::ios::ate);
        if (!in.is_open()) throw FileException("Video not found: " + std::string(GetFileName(path.c_str())));
        long long size = (long long)in.tellg();
        if (size <= 0 || size > MAX_VIDEO_SIZE) throw FileException("A video file can be at most 30 MB");
        std::string bytes((int)size, '\0');
        in.seekg(0);
        in.read(&bytes[0], (std::streamsize)size);
        if (!in) throw FileException("Could not read the video " + std::string(GetFileName(path.c_str())));
        return bytes;
    }

    std::string loadPostVideo(const std::string& fileName) const {
        requireSafeName(fileName);
        return loadVideo(std::string(postVideosFolder()) + "/" + fileName);
    }

    // Saves a new post video under a fresh name and returns that name (temp file + replace).
    std::string savePostVideo(const std::string& bytes) const {
        makeFolder(postVideosFolder());
        long long stamp = Time::now().getSeconds();
        std::string name;
        int n = 1;
        do {
            name = "video_" + std::to_string(stamp) + "_" + std::to_string(n) + ".mpg";
            n++;
        } while (exists(std::string(postVideosFolder()) + "/" + name));
        std::string path = std::string(postVideosFolder()) + "/" + name;
        std::string tempPath = path + ".tmp";
        {
            std::ofstream out(tempPath.c_str(), std::ios::binary | std::ios::trunc);
            if (!out.is_open()) throw FileException("could not write " + tempPath);
            out.write(bytes.data(), (std::streamsize)bytes.length());
            out.flush();
            if (!out) {
                out.close();
                std::remove(tempPath.c_str());
                throw FileException("could not save the video");
            }
        }
        replaceFile(tempPath, path);
        return name;
    }

    void deletePostVideo(const std::string& fileName) const {
        requireSafeName(fileName);
        std::remove((std::string(postVideosFolder()) + "/" + fileName).c_str());
    }

    // A manager found a problem the file format itself could not show
    // (for example two accounts with one username): keep the file as
    // <name>.damaged so the next save cannot overwrite it.
    std::string keepDamagedCopy(const std::string& fileName) const {
        return setAside(pathOf(fileName));
    }

    // ---------- backup and restore (D4) ----------
    // A backup holds the data files below (when they exist) and every post picture and video. activity.log
    // (only ever added to) and export files are not part of it. backup_info.txt is written LAST,
    // so a backup that stopped half-way is not offered for restoring.

    static const int DATA_FILE_COUNT = 12;
    static const char* dataFileName(int index) {
        static const char* names[DATA_FILE_COUNT] = {
            "config.txt", "users.dat", "users_index.txt", "follows.dat", "posts.dat", "comments.dat", "tags.txt",
            "notifications.dat", "messages.dat", "groups.dat", "reports.txt", "stories.dat"
        };
        return names[index];
    }

    std::string backupFolder() const { return folder + "_backup"; }

    bool hasBackup() const { return exists(backupFolder() + "/backup_info.txt"); }

    // When the backup was made ("2026-12-01 10:30"), or "" when there is none.
    std::string backupTime() const {
        std::ifstream in((backupFolder() + "/backup_info.txt").c_str());
        std::string line;
        if (!in.is_open() || !std::getline(in, line)) return "";
        if (!line.empty() && line[line.length() - 1] == '\r') line.erase(line.length() - 1);
        return line;
    }

    // Replaces the backup with the data files as they are now (a file that does not exist now
    // is taken out of the backup too) and adds the post pictures it does not have yet.
    void makeBackup(const Time& now) const {
        std::string to = backupFolder();
        makeFolder(to);
        std::remove((to + "/backup_info.txt").c_str());   // not a finished backup until the end
        for (int i = 0; i < DATA_FILE_COUNT; i++) {
            std::string path = pathOf(dataFileName(i));
            recoverInterruptedSave(path);
            if (exists(path)) copyFile(path, to + "/" + dataFileName(i));
            else std::remove((to + "/" + dataFileName(i)).c_str());
        }
        copyMissingMedia(postImagesFolder(), to + "/pictures");
        copyMissingMedia(postVideosFolder(), to + "/videos");
        std::string tempPath = to + "/backup_info.txt.tmp";
        {
            std::ofstream out(tempPath.c_str(), std::ios::binary | std::ios::trunc);
            if (!out.is_open()) throw FileException("could not write " + tempPath);
            out << now.dateText() << "\n";
            out.flush();
            if (!out) throw FileException("writing " + tempPath + " failed");
        }
        replaceFile(tempPath, to + "/backup_info.txt");
    }

    // Puts the backup's data files back (a data file the backup does not have is removed, so
    // the data is exactly as it was) and copies back any post picture that is missing.
    // Nothing else in the data folder is touched (activity.log, exports, .damaged copies).
    // The managers must load everything again afterwards.
    void restoreBackup() const {
        if (!hasBackup()) throw FileException("There is no backup to restore");
        std::string from = backupFolder();
        for (int i = 0; i < DATA_FILE_COUNT; i++) {
            std::string saved = from + "/" + dataFileName(i);
            if (exists(saved)) copyFile(saved, pathOf(dataFileName(i)));
            else std::remove(pathOf(dataFileName(i)).c_str());
        }
        copyMissingMedia(from + "/pictures", postImagesFolder());
        copyMissingMedia(from + "/videos", postVideosFolder());
    }

    // ---------- activity.log (appended, never rewritten) ----------

    void appendLog(const std::string& kind, const std::string& text) const {
        std::ofstream out(pathOf("activity.log").c_str(), std::ios::app);
        if (!out.is_open()) throw FileException("could not open activity.log");
        out << Time::now() << " | " << kind << " | " << text << "\n";
    }

    // ---------- binary .dat files ----------

    // File layout: header, then for each record: tag byte, size, the object's bytes.
    void saveRecords(const std::string& fileName, Record* const* records, int count) const {
        std::string path = pathOf(fileName);
        std::string tempPath = path + ".tmp";
        {
            std::ofstream out(tempPath.c_str(), std::ios::binary | std::ios::trunc);
            if (!out.is_open()) throw FileException("could not write " + tempPath);
            BinaryIO::writeHeader(out, count);
            for (int i = 0; i < count; i++) {
                std::ostringstream recordStream(std::ios::binary);
                records[i]->write(recordStream);
                std::string bytes = recordStream.str();
                BinaryIO::writeByte(out, records[i]->typeTag());
                BinaryIO::writeInt(out, (int)bytes.length());
                out.write(bytes.data(), (std::streamsize)bytes.length());
            }
            out.flush();
            if (!out) throw FileException("writing " + tempPath + " failed");
        }
        replaceFile(tempPath, path);
    }

    // Loads all records or none. Returns false if the file does not exist.
    // A damaged file is set aside and a FileException explains what happened.
    bool loadRecords(const std::string& fileName, const RecordFactory& factory, RecordSink& sink) const {
        std::string path = pathOf(fileName);
        recoverInterruptedSave(path);
        if (!exists(path)) return false;

        Record** records = nullptr;
        int count = 0;
        {
            std::ifstream in(path.c_str(), std::ios::binary);
            if (!in.is_open()) throw FileException("could not open " + fileName);
            try {
                records = readAllRecords(in, factory, count);
            } catch (const AppException& e) {
                in.close();
                std::string kept = setAside(path);
                throw FileException(fileName + " is damaged (" + e.what() + "). It was kept as "
                                    + kept + " and the program starts without it.");
            }
        }
        for (int i = 0; i < count; i++) {
            try {
                sink.accept(records[i]);   // ownership moves to the sink
            } catch (...) {
                for (int k = i + 1; k < count; k++) delete records[k];   // the sink refused: free the rest
                delete[] records;
                throw;
            }
        }
        delete[] records;
        return true;
    }
};

#endif
