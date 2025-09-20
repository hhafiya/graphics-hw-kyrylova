#include "keyboard/KeyboardEvent.h"

KeyboardEvent::KeyboardEvent()
    : type(EventType::Invalid),
      keyCode(0u) {
}

KeyboardEvent::KeyboardEvent(const EventType type, const unsigned char keyCode)
    : type(type),
      keyCode(keyCode) {
}

bool KeyboardEvent::IsPressed() const {
    return type == EventType::Press;
}

bool KeyboardEvent::IsReleased() const {
    return type == EventType::Release;
}

bool KeyboardEvent::IsValid() const {
    return type == EventType::Invalid;
}

unsigned char KeyboardEvent::GetKeyCode() const {
    return keyCode;
}
