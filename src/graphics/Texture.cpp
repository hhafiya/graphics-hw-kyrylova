#include "Texture.h"
#include "ErrorLogger.h"
#include <WICTextureLoader.h>
#include <DDSTextureLoader.h>
#include "StringHelper.h"

void Texture::SetSRV(ID3D11ShaderResourceView* srv, aiTextureType _type) {
    textureView = srv;
    type = _type;
}

Texture::Texture(ID3D11Device *device, const Color &color, aiTextureType type) {
    Initialize1x1ColorTexture(device, color, type);
}

Texture::Texture(ID3D11Device *device, const Color *colorData, UINT width, UINT height, aiTextureType type) {
    InitializeColorTexture(device, colorData, width, height, type);
}

Texture::Texture(ID3D11Device *device, ID3D11DeviceContext *deviceContext, const std::string &filePath, aiTextureType m_type) {
    type = m_type;

    auto wpath = StringHelper::StringToWide(filePath);
    HRESULT hr;

    if (StringHelper::GetFileExtension(filePath) == ".dds") {
        hr = DirectX::CreateDDSTextureFromFile(device,
            wpath.c_str(),
            texture.GetAddressOf(),
            textureView.GetAddressOf());
    } else {
        UINT loadFlags = GetTextureLoadFlags(type);
        hr = DirectX::CreateWICTextureFromFileEx(device,deviceContext,wpath.c_str(), 0,
            D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0, static_cast<DirectX::WIC_LOADER_FLAGS>(loadFlags),
            texture.GetAddressOf(), textureView.GetAddressOf());
    }
    if (FAILED(hr)) {
        Initialize1x1ColorTexture(device, Colors::UnloadedTextureColor, type);
    }
}

Texture::Texture(ID3D11Device* device, ID3D11DeviceContext* deviceContext, const aiTexture* pTex, aiTextureType m_type) {
    type = m_type;
    if (!pTex) {
        Initialize1x1ColorTexture(device, Colors::UnloadedTextureColor, type);
        return;
    }

    if (pTex->mHeight == 0) {
        std::vector<unsigned char> buffer(pTex->mWidth);
        memcpy(buffer.data(), pTex->pcData, pTex->mWidth);
        HRESULT hr = DirectX::CreateDDSTextureFromMemory(device, buffer.data(), buffer.size(), texture.GetAddressOf(), textureView.GetAddressOf());
        if (FAILED(hr)) {
            Initialize1x1ColorTexture(device, Colors::UnloadedTextureColor, type);
        }
    } else {
        UINT width = pTex->mWidth;
        UINT height = pTex->mHeight;
        std::vector<Color> pixels(width * height);

        for (UINT i = 0; i < width * height; i++) {
            aiTexel& texel = reinterpret_cast<aiTexel*>(pTex->pcData)[i];
            pixels[i] = Color(texel.r, texel.g, texel.b, texel.a);
        }

        InitializeColorTexture(device, pixels.data(), width, height, type);
    }
}


aiTextureType Texture::GetType() {
    return type;
}

ID3D11ShaderResourceView *Texture::GetTextureResourceView() {
    return textureView.Get();
}

ID3D11ShaderResourceView **Texture::GetTextureResourceViewAddress() {
    return textureView.GetAddressOf();
}

void Texture::Initialize1x1ColorTexture(ID3D11Device *device, const Color &colorData, aiTextureType type) {
    InitializeColorTexture(device, &colorData, 1, 1, type);
}

void Texture::InitializeColorTexture(ID3D11Device *device, const Color *colorData, UINT width, UINT height,
                                     aiTextureType m_type) {
    type = m_type;
    CD3D11_TEXTURE2D_DESC textureDesc(DXGI_FORMAT_R8G8B8A8_UNORM, width, height);
    ID3D11Texture2D *p2DTexture = nullptr;
    D3D11_SUBRESOURCE_DATA initialData{};
    initialData.pSysMem = colorData;
    initialData.SysMemPitch = width * sizeof(Color);
    HRESULT hr = device->CreateTexture2D(&textureDesc, &initialData, &p2DTexture);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize texture from color data.");
    }
    texture = static_cast<ID3D11Texture2D *>(p2DTexture);
    CD3D11_SHADER_RESOURCE_VIEW_DESC srvDesc(D3D11_SRV_DIMENSION_TEXTURE2D, textureDesc.Format);
    hr = device->CreateShaderResourceView(texture.Get(), &srvDesc, textureView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create shader resource view from texture generated from color data.");
    }
}

UINT Texture::GetTextureLoadFlags(aiTextureType textureType) {
    UINT loadFlags = 0;

    switch (textureType) {
        case aiTextureType_DIFFUSE:
        case aiTextureType_BASE_COLOR:
        case aiTextureType_EMISSIVE:
        case aiTextureType_SPECULAR:
            loadFlags |= DirectX::WIC_LOADER_FORCE_SRGB;
        break;

        case aiTextureType_NORMALS:
        case aiTextureType_HEIGHT:
        case aiTextureType_OPACITY:
        case aiTextureType_METALNESS:
        case aiTextureType_DIFFUSE_ROUGHNESS:
        case aiTextureType_AMBIENT_OCCLUSION:
            loadFlags |= DirectX::WIC_LOADER_IGNORE_SRGB;
        break;

        default:
            loadFlags |= DirectX::WIC_LOADER_FORCE_SRGB;
        break;
    }

    return loadFlags;
}
