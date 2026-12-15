#ifndef SERIALIZABLE_H
#define SERIALIZABLE_H

#include <istream>
#include <ostream>

// Every model record writes and reads itself through this interface (D1).
// The manager writes the type tag first; the object writes the rest.
class Serializable {
public:
    virtual ~Serializable() = default;
    virtual void write(std::ostream& out) const = 0;
    virtual void read(std::istream& in) = 0;
};

#endif
