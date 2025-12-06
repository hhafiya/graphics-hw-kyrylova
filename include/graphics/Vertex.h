#ifndef VERTEX_H
#define VERTEX_H

#include <DirectXMath.h>

struct Vertex {
    Vertex() = default;
    Vertex(float x, float y, float z, float u, float v, float nx, float ny, float nz)
        : pos(x, y, z), texCoord(u, v), normal(nx, ny, nz) {
    }
    DirectX::XMFLOAT3 pos{};
    DirectX::XMFLOAT2 texCoord{};
    DirectX::XMFLOAT3 normal{};
    DirectX::XMFLOAT3 tangent{};
    DirectX::XMFLOAT3 bitangent{};
};

#endif // VERTEX_H
