#ifndef VERTEX_H
#define VERTEX_H

#include <DirectXMath.h>

struct Vertex {
    Vertex() {
    }

    Vertex(float x, float y, float z, float u, float v)
        : pos(x, y, z), texCoord(u, v) {
    }

    DirectX::XMFLOAT3 pos;
    DirectX::XMFLOAT2 texCoord;
};


#endif // VERTEX_H
