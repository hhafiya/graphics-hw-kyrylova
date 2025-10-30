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
    COM_ERROR_IF_FAILED(hr, "Failed to initialize vertex buffer for mesh.");

    hr = indexbuffer.Initialize(device, indices.data(), indices.size());
    COM_ERROR_IF_FAILED(hr, "Failed to initialize index buffer for mesh.");
}

Mesh::Mesh(const Mesh &mesh) {
    deviceContext = mesh.deviceContext;
    indexbuffer = mesh.indexbuffer;
    vertexbuffer = mesh.vertexbuffer;
    textures = mesh.textures;
    transformMatrix = mesh.transformMatrix;
}

void Mesh::Draw() {
    UINT offset = 0;
    for (int i = 0; i < textures.size(); i++) {
        if (textures[i].GetType() == aiTextureType_DIFFUSE) {
            deviceContext->PSSetShaderResources(0, 1, textures[i].GetTextureResourceViewAddress());
            break;
        }
    }
    deviceContext->IASetVertexBuffers(0, 1, vertexbuffer.GetAddressOf(), vertexbuffer.StridePtr(), &offset);
    deviceContext->IASetIndexBuffer(indexbuffer.Get(), DXGI_FORMAT::DXGI_FORMAT_R32_UINT, 0);
    deviceContext->DrawIndexed(indexbuffer.IndexCount(), 0, 0);
}

const DirectX::XMMATRIX& Mesh::GetTransformMatrix() const {
    return transformMatrix;
}