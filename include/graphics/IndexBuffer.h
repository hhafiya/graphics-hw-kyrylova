#ifndef INDEXBUFFER_H
#define INDEXBUFFER_H

#include <d3d11.h>
#include <wrl/client.h>
#include <vector>

class IndexBuffer {
private:
    IndexBuffer(const IndexBuffer &rhs);

private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    UINT incexCount = 0;

public:
    IndexBuffer() = default;

    ID3D11Buffer *Get() const {
        return buffer.Get();
    }

    ID3D11Buffer *const*GetAddressOf() const {
        return buffer.GetAddressOf();
    }

    UINT IndexCount() const {
        return incexCount;
    }

    HRESULT Initialize(ID3D11Device *device, DWORD *data, UINT m_incexCount) {
        if (buffer.Get() != nullptr) {
            buffer.Reset();
        }
        incexCount = m_incexCount;
        D3D11_BUFFER_DESC indexBufferDesc{};
        indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
        indexBufferDesc.ByteWidth = sizeof(DWORD) * m_incexCount;
        indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
        indexBufferDesc.CPUAccessFlags = 0;
        indexBufferDesc.MiscFlags = 0;

        D3D11_SUBRESOURCE_DATA indexBufferData;
        indexBufferData.pSysMem = data;
        HRESULT hr = device->CreateBuffer(&indexBufferDesc, &indexBufferData, buffer.GetAddressOf());
        return hr;
    }
};

#endif //INDEXBUFFER_H
