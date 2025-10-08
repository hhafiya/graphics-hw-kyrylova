#include "MouseClass.h"

void MouseClass::OnLeftPressed(int x, int y) {
    leftIsDown = true;
    MouseEvent me(MouseEvent::EventType::LPress, x, y);
    eventBuffer.push(me);
}

void MouseClass::OnLeftReleased(int x, int y) {
    leftIsDown = false;
    eventBuffer.emplace(MouseEvent::EventType::LRelease, x, y);
}

void MouseClass::OnRightPressed(int x, int y) {
    rightIsDown = true;
    eventBuffer.emplace(MouseEvent::EventType::RPress, x, y);
}

void MouseClass::OnRightReleased(int x, int y) {
    rightIsDown = false;
    eventBuffer.emplace(MouseEvent::EventType::RRelease, x, y);
}

void MouseClass::OnMiddlePressed(int x, int y) {
    mbuttonDown = true;
    eventBuffer.emplace(MouseEvent::EventType::MPress, x, y);
}

void MouseClass::OnMiddleReleased(int x, int y) {
    mbuttonDown = false;
    eventBuffer.emplace(MouseEvent::EventType::MRelease, x, y);
}

void MouseClass::OnWheelUp(int x, int y) {
    eventBuffer.emplace(MouseEvent::EventType::WheelUp, x, y);
}

void MouseClass::OnWheelDown(int x, int y) {
    eventBuffer.emplace(MouseEvent::EventType::WheelDown, x, y);
}

void MouseClass::OnMouseMove(int m_x, int m_y) {
    x = m_x;
    y = m_y;
    eventBuffer.emplace(MouseEvent::EventType::Move, x, y);
}

void MouseClass::OnMouseMoveRaw(int x, int y) {
    eventBuffer.emplace(MouseEvent::EventType::RAW_MOVE, x, y);
}

bool MouseClass::IsLeftDown() const {
    return leftIsDown;
}

bool MouseClass::IsMiddleDown() const {
    return mbuttonDown;
}

bool MouseClass::IsRightDown() const {
    return rightIsDown;
}

int MouseClass::GetPosX() const {
    return x;
}

int MouseClass::GetPosY() const {
    return y;
}

MousePoint MouseClass::GetPos() {
    return {x, y};
}

bool MouseClass::EventBufferIsEmpty() {
    return eventBuffer.empty();
}

MouseEvent MouseClass::ReadEvent() {
    if (eventBuffer.empty()) {
        return MouseEvent();
    } else {
        MouseEvent e = eventBuffer.front();
        eventBuffer.pop();
        return e;
    }
}
