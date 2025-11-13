#ifndef MESH_H
#define MESH_H
#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBuffer.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include "InstanceBuffer.h"
#include "Texture.h"

class Mesh {
public:
    Mesh(ID3D11Device *device, ID3D11DeviceContext *deviceContext,
         std::vector<Vertex> &vertices, std::vector<DWORD> &indices,
         std::vector<Texture> &textures, const DirectX::XMMATRIX &transformMatrix,
         float opacity);

    Mesh(const Mesh &mesh);
    [[nodiscard]] const DirectX::XMMATRIX& GetTransformMatrix() const;

    [[nodiscard]] ID3D11Buffer* GetVertexBuffer() const { return vertexbuffer.Get(); }
    [[nodiscard]] ID3D11Buffer* GetIndexBuffer() const { return indexbuffer.Get(); }
    [[nodiscard]] const std::vector<Texture>& GetTextures() const { return textures; }
    float GetOpacity() const { return opacity; }
    [[nodiscard]] UINT GetIndexCount() const { return indexbuffer.IndexCount(); }

private:
    VertexBuffer<Vertex> vertexbuffer;
    IndexBuffer indexbuffer;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
    std::vector<Texture> textures;
    float opacity;
    DirectX::XMMATRIX transformMatrix;
};

#endif //MESH_H
