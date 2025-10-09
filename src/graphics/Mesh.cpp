#include "Mesh.h"

Mesh::Mesh(ID3D11Device *device,
           ID3D11DeviceContext *m_deviceContext,
           std::vector<Vertex> &vertices,
           std::vector<DWORD> &indices) {
    deviceContext = m_deviceContext;

    HRESULT hr = vertexbuffer.Initialize(device, vertices.data(), vertices.size());
    COM_ERROR_IF_FAILED(hr, "Failed to initialize vertex buffer for mesh.");

    hr = indexbuffer.Initialize(device, indices.data(), indices.size());
    COM_ERROR_IF_FAILED(hr, "Failed to initialize index buffer for mesh.");
}

Mesh::Mesh(const Mesh &mesh) {
    deviceContext = mesh.deviceContext;
    indexbuffer = mesh.indexbuffer;
    vertexbuffer = mesh.vertexbuffer;
}

void Mesh::Draw() {
    UINT offset = 0;
    deviceContext->IASetVertexBuffers(0, 1, vertexbuffer.GetAddressOf(), vertexbuffer.StridePtr(), &offset);
    deviceContext->IASetIndexBuffer(indexbuffer.Get(), DXGI_FORMAT::DXGI_FORMAT_R32_UINT, 0);
    deviceContext->DrawIndexed(indexbuffer.IndexCount(), 0, 0);
}
