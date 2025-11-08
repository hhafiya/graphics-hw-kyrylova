#include "ShadowMap.h"
#include "ErrorLogger.h"

bool ShadowMap::Initialize(ID3D11Device* device, int width, int height) {
    shadowMapWidth = width;
    shadowMapHeight = height;

    D3D11_TEXTURE2D_DESC depthStencilDesc{};
    depthStencilDesc.Width = shadowMapWidth;
    depthStencilDesc.Height = shadowMapHeight;
    depthStencilDesc.MipLevels = 1;
    depthStencilDesc.ArraySize = 1;
    depthStencilDesc.Format = DXGI_FORMAT_R32_TYPELESS;
    depthStencilDesc.SampleDesc.Count = 1;
    depthStencilDesc.SampleDesc.Quality = 0;
    depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
    depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    depthStencilDesc.CPUAccessFlags = 0;
    depthStencilDesc.MiscFlags = 0;

    HRESULT hr = device->CreateTexture2D(&depthStencilDesc, nullptr, &depthStencilBuffer);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create shadow depth stencil buffer.");
        return false;
    }

    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
    dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice = 0;

    hr = device->CreateDepthStencilView(depthStencilBuffer.Get(), &dsvDesc, &depthStencilView);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create shadow depth stencil view.");
        return false;
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = DXGI_FORMAT_R32_FLOAT;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;

    hr = device->CreateShaderResourceView(depthStencilBuffer.Get(), &srvDesc, &shaderResourceView);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create shadow shader resource view.");
        return false;
    }

    D3D11_SAMPLER_DESC compSamplerDesc{};
    compSamplerDesc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
    compSamplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
    compSamplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
    compSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
    compSamplerDesc.MipLODBias = 0.0f;
    compSamplerDesc.MaxAnisotropy = 1;
    compSamplerDesc.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    compSamplerDesc.MinLOD = 0;
    compSamplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
    compSamplerDesc.BorderColor[0] = compSamplerDesc.BorderColor[1] =
        compSamplerDesc.BorderColor[2] = compSamplerDesc.BorderColor[3] = 1.0f;

    hr = device->CreateSamplerState(&compSamplerDesc, &comparisonSampler);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create shadow comparison sampler state.");
        return false;
    }

    D3D11_SAMPLER_DESC regSamplerDesc{};
    regSamplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    regSamplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
    regSamplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
    regSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
    regSamplerDesc.MipLODBias = 0.0f;
    regSamplerDesc.MaxAnisotropy = 1;
    regSamplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
    regSamplerDesc.MinLOD = 0;
    regSamplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
    regSamplerDesc.BorderColor[0] = regSamplerDesc.BorderColor[1] =
        regSamplerDesc.BorderColor[2] = regSamplerDesc.BorderColor[3] = 1.0f;

    hr = device->CreateSamplerState(&regSamplerDesc, &regularSampler);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create shadow regular sampler state.");
        return false;
    }

    return true;
}

void ShadowMap::SetRenderTarget(ID3D11DeviceContext *context) {
    context->OMSetRenderTargets(0, nullptr, depthStencilView.Get());
}

void ShadowMap::ClearRenderTarget(ID3D11DeviceContext *context) {
    context->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
}

void ShadowMap::SetShaderResource(ID3D11DeviceContext* context, UINT srvSlot, ShadowMode mode) {
    ID3D11ShaderResourceView* srv = shaderResourceView.Get();
    context->PSSetShaderResources(srvSlot, 1, &srv);

    ID3D11SamplerState* samplers[2] = { nullptr, nullptr };

    switch (mode) {
        case ShadowMode::NoPCF_NoComparison:
        case ShadowMode::PCF_NoComparison:
            samplers[0] = nullptr;
        samplers[1] = regularSampler.Get();
        break;

        case ShadowMode::NoPCF_Comparison:
        case ShadowMode::PCF_Comparison:
            samplers[0] = comparisonSampler.Get();
        samplers[1] = nullptr;
        break;
    }
    context->PSSetSamplers(1, 2, samplers);
}

void ShadowMap::ClearShaderResource(ID3D11DeviceContext* context, UINT slot, UINT samplerSlot) {
    ID3D11ShaderResourceView* nullSrv = nullptr;
    context->PSSetShaderResources(slot, 1, &nullSrv);
    ID3D11SamplerState* nullSampler = nullptr;
    context->PSSetSamplers(samplerSlot, 1, &nullSampler);
}

void ShadowMap::SetViewport(ID3D11DeviceContext *context) const {
    D3D11_VIEWPORT shadowViewport;
    shadowViewport.TopLeftX = 0.0f;
    shadowViewport.TopLeftY = 0.0f;
    shadowViewport.Width = static_cast<float>(shadowMapWidth);
    shadowViewport.Height = static_cast<float>(shadowMapHeight);
    shadowViewport.MinDepth = 0.0f;
    shadowViewport.MaxDepth = 1.0f;
    context->RSSetViewports(1, &shadowViewport);
}