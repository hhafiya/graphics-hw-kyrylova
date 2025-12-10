#ifndef VERTEX_H
#define VERTEX_H

#include <DirectXMath.h>
#include <d3d11.h>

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

    UINT boneIDs[4] = {0,0,0,0};
    float weights[4] = {0,0,0,0};

    void AddBoneData(UINT id, float weight) {
        for (int i=0; i<4; i++) {
            if (weights[i] == 0.0f) {
                boneIDs[i] = id;
                weights[i] = weight;
                return;
            }
        }
    }
};

#endif // VERTEX_H
