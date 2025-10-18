#ifndef INSTANCEBUFFER_H
#define INSTANCEBUFFER_H

#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <vector>
#include <algorithm>

struct InstanceData
{
    DirectX::XMFLOAT4X4 world;
    float alpha;
};

class InstanceBuffer
{
public:
    InstanceBuffer() = default;
    ~InstanceBuffer() = default;

    bool Initialize(ID3D11Device* device, UINT initialCapacity);
    void EnsureCapacity(ID3D11Device* device, UINT requiredCount);
    void UpdateData(ID3D11DeviceContext* context, const std::vector<InstanceData>& data);

    ID3D11Buffer* Get() const { return buffer.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    UINT capacity = 0;
};

#endif //INSTANCEBUFFER_H
