#ifndef MOUSECLASS_H
#define MOUSECLASS_H

#include "MouseEvent.h"
#include <queue>

class MouseClass {
public:
    void OnLeftPressed(int x, int y);
    void OnLeftReleased(int x, int y);
    void OnRightPressed(int x, int y);
    void OnRightReleased(int x, int y);
    void OnMiddlePressed(int x, int y);
    void OnMiddleReleased(int x, int y);
    void OnWheelUp(int x, int y);
    void OnWheelDown(int x, int y);
    void OnMouseMove(int x, int y);
    void OnMouseMoveRaw(int x, int y);
    [[nodiscard]] bool IsLeftDown() const;
    [[nodiscard]] bool IsMiddleDown() const;
    [[nodiscard]] bool IsRightDown() const;
    [[nodiscard]] int GetPosX() const;
    [[nodiscard]] int GetPosY() const;
    MousePoint GetPos();
    bool EventBufferIsEmpty();
    MouseEvent ReadEvent();

private:
    std::queue<MouseEvent> eventBuffer;
    bool leftIsDown = false;
    bool rightIsDown = false;
    bool mbuttonDown = false;
    int x = 0;
    int y = 0;
};
#endif //MOUSECLASS_H
