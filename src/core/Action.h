#ifndef ACTION_H
#define ACTION_H

#include <string>

// A small command object: something the user can do (T3, I7, I6).
// A button and a keyboard shortcut can hold the same action: one action,
// two triggers. Some actions can be taken back for a short time (I7): after
// execute() they answer canUndo() true, then either undo() runs, or commit()
// makes the change final once the undo time is over.
class Action {
public:
    virtual ~Action() {}
    virtual void execute() = 0;
    virtual std::string label() const = 0;

    virtual bool canUndo() const { return false; }
    virtual void undo() {}
    virtual void commit() {}
};

#endif
