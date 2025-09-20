#ifndef KEYBOARDEVENT_H
#define KEYBOARDEVENT_H

class KeyboardEvent {
public:
    enum EventType {
        Press,
        Release,
        Invalid
    };

    KeyboardEvent();

    KeyboardEvent(const EventType type, const unsigned char keyCode);

    bool IsPressed() const;

    bool IsReleased() const;

    bool IsValid() const;

    unsigned char GetKeyCode() const;

private:
    EventType type;
    unsigned char keyCode;
};
#endif //KEYBOARDEVENT_H
