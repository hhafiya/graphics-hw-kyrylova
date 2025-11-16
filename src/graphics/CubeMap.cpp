#include "CubeMap.h"
#include "WICTextureLoader.h"

struct SkyVertex { DirectX::XMFLOAT3 pos; };

bool CubeMap::Initialize(ID3D11Device* device, ID3D11DeviceContext* context, const SkyboxShaderProgram& shaderHandle)
{
    m_device = device;
    m_context = context;

    shaderProgram = shaderHandle;

    HRESULT hr = cb_vs_sky.Initialize(m_device, m_context);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize vertex constant buffer.");
        return false;
    }

    if (!LoadCubeTextures(device, skyboxFiles)) return false;
    if (!CreateCubeGeometry(device)) return false;
    if (!CreateStates(device)) return false;
    return true;
}

bool CubeMap::LoadCubeTextures(ID3D11Device* device, const std::vector<std::wstring>& files)
{
    if (files.size() != 6) return false;

    ID3D11Texture2D* faces[6] = {};

    for (int i = 0; i < 6; ++i) {
        ID3D11Resource* tmp = nullptr;
        HRESULT hr = DirectX::CreateWICTextureFromFile(device, files[i].c_str(), &tmp, nullptr);
        if (FAILED(hr) || !tmp) {
            for (int j = 0; j < i; ++j) if (faces[j]) faces[j]->Release();
            return false;
        }
        hr = tmp->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&faces[i]);
        tmp->Release();
        if (FAILED(hr) || !faces[i]) {
            for (int j = 0; j <= i; ++j) if (faces[j]) faces[j]->Release();
            return false;
        }
    }

    D3D11_TEXTURE2D_DESC desc{};
    faces[0]->GetDesc(&desc);
    desc.ArraySize = 6;
    desc.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;

    ID3D11Texture2D* cubeTex = nullptr;
    HRESULT hr = device->CreateTexture2D(&desc, nullptr, &cubeTex);
    if (FAILED(hr)) {
        for (int i = 0; i < 6; ++i) faces[i]->Release();
        return false;
    }

    for (int face = 0; face < 6; ++face) {
        for (UINT mip = 0; mip < desc.MipLevels; ++mip) {
            UINT srcSub = D3D11CalcSubresource(mip, 0, desc.MipLevels);
            UINT dstSub = D3D11CalcSubresource(mip, face, desc.MipLevels);
            m_context->CopySubresourceRegion(cubeTex, dstSub, 0, 0, 0, faces[face], srcSub, nullptr);
        }
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = desc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
    srvDesc.TextureCube.MipLevels = desc.MipLevels;
    srvDesc.TextureCube.MostDetailedMip = 0;

    hr = device->CreateShaderResourceView(cubeTex, &srvDesc, cubeSRV.GetAddressOf());

    cubeTex->Release();
    for (int i = 0; i < 6; ++i) faces[i]->Release();

    return SUCCEEDED(hr);
}

bool CubeMap::CreateCubeGeometry(ID3D11Device* device)
{
    SkyVertex v[] = {
        // Front
        {{-1,1,1}}, {{1,1,1}}, {{1,-1,1}},
        {{-1,1,1}}, {{1,-1,1}}, {{-1,-1,1}},
        // Back
        {{-1,1,-1}}, {{1,-1,-1}}, {{1,1,-1}},
        {{-1,1,-1}}, {{-1,-1,-1}}, {{1,-1,-1}},
        // Left
        {{-1,1,-1}}, {{-1,1,1}}, {{-1,-1,1}},
        {{-1,1,-1}}, {{-1,-1,1}}, {{-1,-1,-1}},
        // Right
        {{1,1,1}}, {{1,1,-1}}, {{1,-1,-1}},
        {{1,1,1}}, {{1,-1,-1}}, {{1,-1,1}},
        // Top
        {{-1,1,-1}}, {{1,1,-1}}, {{1,1,1}},
        {{-1,1,-1}}, {{1,1,1}}, {{-1,1,1}},
        // Bottom
        {{-1,-1,1}}, {{1,-1,1}}, {{1,-1,-1}},
        {{-1,-1,1}}, {{1,-1,-1}}, {{-1,-1,-1}},
    };


    D3D11_BUFFER_DESC vb{};
    vb.Usage = D3D11_USAGE_DEFAULT;
    vb.ByteWidth = sizeof(v);
    vb.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit{ v };
    if (FAILED(device->CreateBuffer(&vb, &vinit, vertexBuffer.GetAddressOf()))) return false;

    return true;
}

bool CubeMap::CreateStates(ID3D11Device* device)
{
    D3D11_DEPTH_STENCIL_DESC ds{};
    ds.DepthEnable = TRUE;
    ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    ds.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    if (FAILED(device->CreateDepthStencilState(&ds, depthDisableState.GetAddressOf()))) return false;

    D3D11_RASTERIZER_DESC rs{};
    rs.FillMode = D3D11_FILL_SOLID;
    rs.CullMode = D3D11_CULL_NONE;
    rs.DepthClipEnable = TRUE;
    if (FAILED(device->CreateRasterizerState(&rs, rasterizerNoCull.GetAddressOf()))) return false;

    return true;
}

void CubeMap::Render(ID3D11DeviceContext* context, DirectX::XMMATRIX& view, DirectX::XMMATRIX& proj)
{
    context->OMSetDepthStencilState(depthDisableState.Get(), 0);
    context->RSSetState(rasterizerNoCull.Get());

    UINT stride = sizeof(SkyVertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), &stride, &offset);
    // Видали цю лінію якщо indexBuffer не використовується:
    // context->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Зберегти оригінальну позицію камери
    DirectX::XMVECTOR originalPos = view.r[3];

    // Видалити трансляцію з view матриці
    view.r[3] = DirectX::XMVectorSet(0, 0, 0, 1);

    // Правильно обчислити viewProj
    DirectX::XMMATRIX viewProj = view * proj;

    // Призначити матрицю УЖЕ транспонованої
    cb_vs_sky.data.matr = DirectX::XMMatrixTranspose(viewProj);
    cb_vs_sky.ApplyChanges();

    context->VSSetConstantBuffers(0, 1, cb_vs_sky.GetAddressOf());
    context->IASetInputLayout(shaderProgram.inputLayout);
    context->VSSetShader(shaderProgram.vertexShader, nullptr, 0);
    context->PSSetShader(shaderProgram.pixelShader, nullptr, 0);

    context->PSSetShaderResources(0, 1, cubeSRV.GetAddressOf());

    // Draw 36 вертексів (6 сторін × 6 вертексів на сторону)
    context->Draw(36, 0);

    context->OMSetDepthStencilState(nullptr, 0);

    // Відновити оригінальну view матрицю для інших об'єктів
    view.r[3] = originalPos;
}
