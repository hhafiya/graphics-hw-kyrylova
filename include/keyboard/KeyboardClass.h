#ifndef KEYBOARDCLASS_H
#define KEYBOARDCLASS_H

#include "KeyboardEvent.h"
#include <queue>

class KeyboardClass {
public:
    KeyboardClass();
    bool KeyIsPressed(unsigned char keycode);
    bool KeyBufferIsEmpty();
    bool CharBufferIsEmpty();
    KeyboardEvent ReadKey();
    unsigned char ReadChar();
    void OnKeyPressed(unsigned char key);
    void OnKeyReleased(unsigned char key);
    void OnChar(unsigned char key);
    void EnableAutoRepeatKeys();
    void DisableAutoRepeatKeys();
    void EnableAutoRepeatChars();
    void DisableAutoRepeatChars();
    [[nodiscard]] bool IsKeysAutoRepeat() const;
    [[nodiscard]] bool IsCharsAutoRepeat() const;

private:
    bool autoRepeatKeys = false;
    bool autoRepeatChars = false;
    bool keyStates[256];
    std::queue<KeyboardEvent> keyBuffer;
    std::queue<unsigned char> charBuffer;
};
#endif //KEYBOARDCLASS_H
