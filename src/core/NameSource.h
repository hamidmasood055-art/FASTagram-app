#ifndef NAMESOURCE_H
#define NAMESOURCE_H

#include <string>

// Answers "what is the name (and the avatar picture) of account N?" for code
// that only holds Ids, such as a post drawing its author. UserManager implements
// it, so a profile change shows everywhere at once (A4).
class NameSource {
public:
    virtual ~NameSource() {}
    virtual std::string nameOf(int accountId) const = 0;
    virtual std::string avatarOf(int accountId) const { (void)accountId; return ""; }   // "" = no picture
};

#endif
