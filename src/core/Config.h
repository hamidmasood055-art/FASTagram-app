#ifndef CONFIG_H
#define CONFIG_H

#include <istream>
#include <ostream>
#include <string>
#include "core/FileException.h"
#include "core/QuietHours.h"

// Kinds of record that get their own Id counter (saved in config.txt).
enum IdKind {
    ID_ACCOUNT, ID_POST, ID_COMMENT, ID_CHAT, ID_MESSAGE,
    ID_NOTIFICATION, ID_STORY, ID_GROUP, ID_REQUEST, ID_HIGHLIGHT, ID_KIND_COUNT
};

// The settings held in config.txt: theme, window size, usage limit, the calm-mode
// switches (X9: hidden like counts, quiet hours from/until, the long-scrolling reminder)
// and the next free Id of each record kind. Setters keep every value legal.
class Config {
private:
    bool darkTheme;
    int windowWidth;
    int windowHeight;
    int usageLimitMinutes;
    bool hideLikeCounts;     // X9 calm mode
    bool quietHoursOn;
    int quietStartHour;
    int quietEndHour;
    bool scrollReminderOn;
    int nextIds[ID_KIND_COUNT];

    static void requireHour(int hour, const char* key) {
        if (hour < 0 || hour > 23) throw FileException(std::string(key) + " must be an hour from 0 to 23");
    }

public:
    static const int MIN_WIDTH = 360;
    static const int MIN_HEIGHT = 640;
    static const int MAX_SIZE = 10000;
    static const int MAX_USAGE_MINUTES = 1440;

    Config()
        : darkTheme(false), windowWidth(480), windowHeight(820), usageLimitMinutes(60), hideLikeCounts(false),
          quietHoursOn(false), quietStartHour(22), quietEndHour(7), scrollReminderOn(false) {
        for (int i = 0; i < ID_KIND_COUNT; i++) nextIds[i] = 1;
    }

    static const char* idKeyName(int kind) {
        static const char* names[ID_KIND_COUNT] = {
            "next_account_id", "next_post_id", "next_comment_id", "next_chat_id", "next_message_id",
            "next_notification_id", "next_story_id", "next_group_id", "next_request_id", "next_highlight_id"
        };
        return names[kind];
    }

    bool isDarkTheme() const { return darkTheme; }
    int getWindowWidth() const { return windowWidth; }
    int getWindowHeight() const { return windowHeight; }
    int getUsageLimitMinutes() const { return usageLimitMinutes; }
    int getNextId(IdKind kind) const { return nextIds[kind]; }

    // ----- calm mode (X9) -----
    bool hidesLikeCounts() const { return hideLikeCounts; }
    bool isQuietHoursOn() const { return quietHoursOn; }
    QuietHours quietHours() const { return QuietHours(quietStartHour, quietEndHour); }
    bool isScrollReminderOn() const { return scrollReminderOn; }

    Config& setHideLikeCounts(bool on) { hideLikeCounts = on; return *this; }
    Config& setQuietHoursOn(bool on) { quietHoursOn = on; return *this; }
    Config& setQuietHours(int startHour, int endHour) {
        requireHour(startHour, "calm_quiet_start");
        requireHour(endHour, "calm_quiet_end");
        quietStartHour = startHour;
        quietEndHour = endHour;
        return *this;
    }
    Config& setScrollReminderOn(bool on) { scrollReminderOn = on; return *this; }

    Config& setDarkTheme(bool on) { darkTheme = on; return *this; }

    // Too small or absurd sizes are clamped, not rejected: a window must always open.
    Config& setWindowSize(int width, int height) {
        windowWidth = width < MIN_WIDTH ? MIN_WIDTH : (width > MAX_SIZE ? MAX_SIZE : width);
        windowHeight = height < MIN_HEIGHT ? MIN_HEIGHT : (height > MAX_SIZE ? MAX_SIZE : height);
        return *this;
    }

    Config& setUsageLimitMinutes(int minutes) {
        if (minutes < 1 || minutes > MAX_USAGE_MINUTES)
            throw FileException("usage_limit_minutes must be between 1 and " + std::to_string(MAX_USAGE_MINUTES));
        usageLimitMinutes = minutes;
        return *this;
    }

    Config& setNextId(IdKind kind, int value) {
        if (value < 1) throw FileException(std::string(idKeyName(kind)) + " must be 1 or more");
        nextIds[kind] = value;
        return *this;
    }

    // Removes spaces and tabs at both ends (people edit this file by hand).
    static std::string trim(const std::string& text) {
        int start = 0;
        int end = (int)text.length();
        while (start < end && (text[start] == ' ' || text[start] == '\t')) start++;
        while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) end--;
        return text.substr(start, end - start);
    }

    // Reads a whole number; false if the text is not one.
    static bool parseInt(const std::string& text, int& result) {
        if (text.empty() || text.length() > 9) return false;   // 9 digits always fits in an int
        int value = 0;
        for (int i = 0; i < (int)text.length(); i++) {
            if (text[i] < '0' || text[i] > '9') return false;
            value = value * 10 + (text[i] - '0');
        }
        result = value;
        return true;
    }
};

// config.txt format: one key=value per line; lines starting with # are comments.
inline std::ostream& operator<<(std::ostream& out, const Config& c) {
    out << "# FASTagram settings - you may edit this file while the program is closed\n";
    out << "theme=" << (c.isDarkTheme() ? "dark" : "light") << "\n";
    out << "window_width=" << c.getWindowWidth() << "\n";
    out << "window_height=" << c.getWindowHeight() << "\n";
    out << "usage_limit_minutes=" << c.getUsageLimitMinutes() << "\n";
    out << "calm_hide_likes=" << (c.hidesLikeCounts() ? 1 : 0) << "\n";
    out << "calm_quiet_hours=" << (c.isQuietHoursOn() ? 1 : 0) << "\n";
    out << "calm_quiet_start=" << c.quietHours().getStartHour() << "\n";
    out << "calm_quiet_end=" << c.quietHours().getEndHour() << "\n";
    out << "calm_scroll_reminder=" << (c.isScrollReminderOn() ? 1 : 0) << "\n";
    for (int i = 0; i < ID_KIND_COUNT; i++)
        out << Config::idKeyName(i) << "=" << c.getNextId((IdKind)i) << "\n";
    return out;
}

// Unknown keys are ignored; a bad value throws FileException naming the line.
inline std::istream& operator>>(std::istream& in, Config& c) {
    Config result;
    int width = result.getWindowWidth();
    int height = result.getWindowHeight();
    int quietStart = result.quietHours().getStartHour();
    int quietEnd = result.quietHours().getEndHour();
    std::string line;
    int lineNumber = 0;

    while (std::getline(in, line)) {
        lineNumber++;
        if (!line.empty() && line[line.length() - 1] == '\r') line.erase(line.length() - 1);
        line = Config::trim(line);
        if (line.empty() || line[0] == '#') continue;

        std::string where = "config.txt line " + std::to_string(lineNumber) + ": ";
        int equals = (int)line.find('=');
        if (equals <= 0) throw FileException(where + "expected key=value");
        std::string key = Config::trim(line.substr(0, equals));
        std::string value = Config::trim(line.substr(equals + 1));

        if (key == "theme") {
            if (value == "dark") result.setDarkTheme(true);
            else if (value == "light") result.setDarkTheme(false);
            else throw FileException(where + "theme must be dark or light");
            continue;
        }

        int number = 0;
        bool isNumber = Config::parseInt(value, number);
        bool known = true;
        try {
            if (key == "window_width") width = number;
            else if (key == "window_height") height = number;
            else if (key == "usage_limit_minutes") { if (isNumber) result.setUsageLimitMinutes(number); }
            else if (key == "calm_quiet_start") { if (isNumber) quietStart = number; }
            else if (key == "calm_quiet_end") { if (isNumber) quietEnd = number; }
            else if (key == "calm_hide_likes" || key == "calm_quiet_hours" || key == "calm_scroll_reminder") {
                if (isNumber && number > 1) throw FileException(key + " must be 0 (off) or 1 (on)");
                if (key == "calm_hide_likes") result.setHideLikeCounts(number == 1);
                else if (key == "calm_quiet_hours") result.setQuietHoursOn(number == 1);
                else result.setScrollReminderOn(number == 1);
            }
            else {
                known = false;
                for (int i = 0; i < ID_KIND_COUNT; i++) {
                    if (key == Config::idKeyName(i)) {
                        known = true;
                        if (isNumber) result.setNextId((IdKind)i, number);
                    }
                }
            }
        } catch (const FileException& e) {
            throw FileException(where + e.what());   // add the line number to the setter's message
        }
        if (known && !isNumber) throw FileException(where + key + " must be a whole number");
    }
    result.setWindowSize(width, height);
    result.setQuietHours(quietStart, quietEnd);   // an hour outside 0-23 is refused (the file is set aside)
    c = result;
    in.clear();   // reaching the end of the file is not an error
    return in;
}

#endif
