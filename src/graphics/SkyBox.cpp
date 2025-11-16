#include "SkyBox.h"
#include "WICTextureLoader.h"

bool SkyBox::Initialize(ID3D11Device *device, ID3D11DeviceContext *context, const SkyboxShaderProgram &shaderHandle) {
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
    return true;
}

bool SkyBox::LoadCubeTextures(ID3D11Device *device, const std::vector<std::wstring> &files) {
    if (files.size() != 6) return false;

    ID3D11Texture2D *faces[6] = {};

    for (int i = 0; i < 6; ++i) {
        ID3D11Resource *tmp = nullptr;
        HRESULT hr = DirectX::CreateWICTextureFromFile(device, files[i].c_str(), &tmp, nullptr);
        if (FAILED(hr) || !tmp) {
            for (int j = 0; j < i; ++j) if (faces[j]) faces[j]->Release();
            return false;
        }
        hr = tmp->QueryInterface(__uuidof(ID3D11Texture2D), (void **) &faces[i]);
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

    ID3D11Texture2D *cubeTex = nullptr;
    HRESULT hr = device->CreateTexture2D(&desc, nullptr, &cubeTex);
    if (FAILED(hr)) {
        for (auto* face : faces) {
            if (face) face->Release();
        }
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
    for (auto* face : faces) {
        if (face) face->Release();
    }

    return SUCCEEDED(hr);
}

bool SkyBox::CreateCubeGeometry(ID3D11Device *device) {
    SkyVertex v[] = {
        // Front face
        {{-1, 1, 1}}, // 0
        {{1, 1, 1}}, // 1
        {{1, -1, 1}}, // 2
        {{-1, -1, 1}}, // 3

        // Back face
        {{-1, 1, -1}}, // 4
        {{1, 1, -1}}, // 5
        {{1, -1, -1}}, // 6
        {{-1, -1, -1}}, // 7
    };

    DWORD indices[] = {
        // Front (+Z)
        0, 1, 2,
        0, 2, 3,

        // Back (-Z)
        5, 4, 7,
        5, 7, 6,

        // Left (-X)
        4, 0, 3,
        4, 3, 7,

        // Right (+X)
        1, 5, 6,
        1, 6, 2,

        // Top (+Y)
        4, 5, 1,
        4, 1, 0,

        // Bottom (-Y)
        3, 2, 6,
        3, 6, 7,
    };

    HRESULT hr = vertexBuffer.Initialize(device, v, 8);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize vertex buffer for cube map.");
        return false;
    }

    hr = indexBuffer.Initialize(device, indices, 36);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize index buffer for cube map.");
        return false;
    }

    return true;
}

void SkyBox::Render(ID3D11DeviceContext *context, ID3D11DepthStencilState *depthWriteOffState, DirectX::XMMATRIX &view,
                    DirectX::XMMATRIX &proj) {
    ID3D11DepthStencilState *oldDepthState = nullptr;
    UINT oldStencilRef = 0;
    context->OMGetDepthStencilState(&oldDepthState, &oldStencilRef);

    context->OMSetDepthStencilState(depthWriteOffState, 0);

    UINT stride = sizeof(SkyVertex);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), &stride, &offset);
    context->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
    DirectX::XMMATRIX viewSky = view;
    viewSky.r[3] = DirectX::XMVectorSet(0, 0, 0, 1);
    DirectX::XMMATRIX viewProj = viewSky * proj;

    cb_vs_sky.data.matr = DirectX::XMMatrixTranspose(viewProj);
    cb_vs_sky.ApplyChanges();

    context->VSSetConstantBuffers(0, 1, cb_vs_sky.GetAddressOf());
    context->IASetInputLayout(shaderProgram.inputLayout);
    context->VSSetShader(shaderProgram.vertexShader, nullptr, 0);
    context->PSSetShader(shaderProgram.pixelShader, nullptr, 0);

    context->PSSetShaderResources(0, 1, cubeSRV.GetAddressOf());

    context->DrawIndexed(indexBuffer.IndexCount(), 0, 0);
    context->OMSetDepthStencilState(oldDepthState, oldStencilRef);
    if (oldDepthState) oldDepthState->Release();
}
