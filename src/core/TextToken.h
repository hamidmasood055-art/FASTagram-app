#ifndef TEXTTOKEN_H
#define TEXTTOKEN_H

#include <string>

enum TokenKind { TOKEN_TEXT, TOKEN_TAG, TOKEN_MENTION, TOKEN_WEB };

// One run of a text in one style: plain text, a #tag, an @mention (P6) or a web
// address, plain, bold or italic (B8).
class TextToken {
private:
    TokenKind kind;
    std::string text;   // as written, including the # or @ (without the * and _ signs of a style)
    bool bold;
    bool italic;

public:
    TextToken() : kind(TOKEN_TEXT), text(""), bold(false), italic(false) {}
    TextToken(TokenKind tokenKind, const std::string& written, bool isBoldText = false, bool isItalicText = false)
        : kind(tokenKind), text(written), bold(isBoldText), italic(isItalicText) {}

    TokenKind getKind() const { return kind; }
    const std::string& getText() const { return text; }
    bool isLink() const { return kind != TOKEN_TEXT; }
    bool isBold() const { return bold; }
    bool isItalic() const { return italic; }

    // The tag or username without its symbol, in lower case; a web address as it is ("" for plain text).
    std::string value() const {
        if (kind == TOKEN_TEXT) return "";
        if (kind == TOKEN_WEB) return text;
        std::string result = text.substr(1);
        for (int i = 0; i < (int)result.length(); i++)
            if (result[i] >= 'A' && result[i] <= 'Z') result[i] = (char)(result[i] - 'A' + 'a');
        return result;
    }
};

#endif
