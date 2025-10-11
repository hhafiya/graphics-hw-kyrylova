#include "GeometrySystem.h"
#include "InstanceBuffer.h"

bool InstanceBuffer::Initialize(ID3D11Device* device, UINT initialCapacity) {
    capacity = initialCapacity;

    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.ByteWidth = sizeof(InstanceData) * capacity;
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = device->CreateBuffer(&desc, nullptr, buffer.GetAddressOf());
    return SUCCEEDED(hr);
}

void InstanceBuffer::EnsureCapacity(ID3D11Device* device, UINT requiredCount) {
    if (requiredCount <= capacity)
        return;

    capacity = std::max(requiredCount, capacity * 2);

    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.ByteWidth = sizeof(InstanceData) * capacity;
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    buffer.Reset();
    device->CreateBuffer(&desc, nullptr, buffer.GetAddressOf());
}

void InstanceBuffer::UpdateData(ID3D11DeviceContext* context, const std::vector<InstanceData>& data) {
    if (data.empty())
        return;

    D3D11_MAPPED_SUBRESOURCE mapped;
    context->Map(buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    memcpy(mapped.pData, data.data(), sizeof(InstanceData) * data.size());
    context->Unmap(buffer.Get(), 0);
}
