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

Texture::Texture(ID3D11Device *device, const std::string &filePath, aiTextureType m_type) {
    type = m_type;
    if (StringHelper::GetFileExtension(filePath) == ".dds") {
        HRESULT hr = DirectX::CreateDDSTextureFromFile(device, StringHelper::StringToWide(filePath).c_str(),
                                                       texture.GetAddressOf(), textureView.GetAddressOf());
        if (FAILED(hr)) {
            Initialize1x1ColorTexture(device, Colors::UnloadedTextureColor, type);
        }
        return;
    } else {
        HRESULT hr = DirectX::CreateWICTextureFromFile(device, StringHelper::StringToWide(filePath).c_str(),
                                                       texture.GetAddressOf(), textureView.GetAddressOf());
        if (FAILED(hr)) {
            Initialize1x1ColorTexture(device, Colors::UnloadedTextureColor, type);
        }
        return;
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

    // ✅ Тільки ця зміна - sRGB для diffuse
    DXGI_FORMAT format = (m_type == aiTextureType_DIFFUSE)
                        ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB
                        : DXGI_FORMAT_R8G8B8A8_UNORM;

    CD3D11_TEXTURE2D_DESC textureDesc(format, width, height);
    ID3D11Texture2D *p2DTexture = nullptr;
    D3D11_SUBRESOURCE_DATA initialData{};
    initialData.pSysMem = colorData;
    initialData.SysMemPitch = width * sizeof(Color);
    HRESULT hr = device->CreateTexture2D(&textureDesc, &initialData, &p2DTexture);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize texture from color data.");
    }
    texture = static_cast<ID3D11Texture2D *>(p2DTexture);

    CD3D11_SHADER_RESOURCE_VIEW_DESC srvDesc(D3D11_SRV_DIMENSION_TEXTURE2D, format);
    hr = device->CreateShaderResourceView(texture.Get(), &srvDesc, textureView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create shader resource view from texture generated from color data.");
    }
}