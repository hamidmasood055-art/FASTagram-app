#ifndef TIMER_H
#define TIMER_H

// A countdown for the story viewer (S2): it lasts `duration` seconds and is moved on
// by the time each frame took, so a screen can pause it simply by not moving it on
// (while a reply is typed, or the viewer list is open). A small value class.
class Timer {
private:
    double duration;   // seconds, more than 0
    double elapsed;    // seconds so far, 0..duration

public:
    explicit Timer(double seconds) : duration(seconds > 0.0 ? seconds : 1.0), elapsed(0.0) {}

    void restart() { elapsed = 0.0; }

    // Moves on by `seconds` (the frame time); never past the end.
    void advance(double seconds) {
        if (seconds <= 0.0) return;
        elapsed += seconds;
        if (elapsed > duration) elapsed = duration;
    }

    // 0 at the start, 1 at the end: the length of the progress bar.
    float progress() const { return (float)(elapsed / duration); }
    bool isDone() const { return elapsed >= duration; }
    double getDuration() const { return duration; }
};

#endif
