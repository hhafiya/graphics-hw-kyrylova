#ifndef VERTEX_H
#define VERTEX_H

#include <DirectXMath.h>

struct Vertex {
    DirectX::XMFLOAT3 pos;

    Vertex() {
    }

    Vertex(float x, float y, float z)
        : pos(x, y, z) {
    }
};

#endif // VERTEX_H
