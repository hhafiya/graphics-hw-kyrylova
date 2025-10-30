#include "Mesh.h"

Mesh::Mesh(ID3D11Device *device,
           ID3D11DeviceContext *m_deviceContext,
           std::vector<Vertex> &vertices,
           std::vector<DWORD> &indices,
           std::vector<Texture> &m_textures,
           const DirectX::XMMATRIX &m_transformMatrix) {
    deviceContext = m_deviceContext;
    textures = m_textures;
    transformMatrix = m_transformMatrix;

    HRESULT hr = vertexbuffer.Initialize(device, vertices.data(), vertices.size());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize vertex buffer for mesh.");
    }

    hr = indexbuffer.Initialize(device, indices.data(), indices.size());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize index buffer for mesh.");
    }
}

Mesh::Mesh(const Mesh &mesh) {
    deviceContext = mesh.deviceContext;
    indexbuffer = mesh.indexbuffer;
    vertexbuffer = mesh.vertexbuffer;
    textures = mesh.textures;
    transformMatrix = mesh.transformMatrix;
}

const DirectX::XMMATRIX& Mesh::GetTransformMatrix() const {
    return transformMatrix;
}