#include "graphics/Graphics.h"

bool Graphics::Initialize(HWND hwnd, int width, int height) {
    if (!InitializeDirectX(hwnd, width, height)) {
        return false;
    };
    return true;
}

void Graphics::Render() {
    float bgcolor[4] = { 0.4f, 0.2f, 0.5f, 1.0f };
    this->deviceContext->ClearRenderTargetView(this->renderTargetView.Get(), bgcolor);
    this->swapChain->Present(1, 0);
}

bool Graphics::InitializeDirectX(HWND hwnd, int width, int height) {
    std::vector<AdapterData> adapters = AdapterReader::GetAdapters();

    if (adapters.size() < 1) {
        ErrorLogger::Log("No IDXGI adapters found.");
        return false;
    }

    DXGI_SWAP_CHAIN_DESC scd;
    ZeroMemory(&scd, sizeof(scd));
    scd.BufferDesc.Width = width;
    scd.BufferDesc.Height = height;
    scd.BufferDesc.RefreshRate.Numerator = 60;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
    scd.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;

    scd.SampleDesc.Count = 1;
    scd.SampleDesc.Quality = 0;

    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hwnd;
    scd.BufferCount = 1;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    scd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;


    HRESULT hr;
    hr = D3D11CreateDeviceAndSwapChain(adapters[0].pAdapter,
                                  D3D_DRIVER_TYPE_UNKNOWN,
                                  NULL, NULL, NULL, 0,
                                  D3D11_SDK_VERSION,
                                  &scd, this->swapChain.GetAddressOf(),
                                  this->device.GetAddressOf(),
                                  NULL, this->deviceContext.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log("Failed to create swap chain.");
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    hr = this->swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(backBuffer.GetAddressOf()));
    if (FAILED(hr)) {
        ErrorLogger::Log("GetBuffer failed.");
        return false;
    }

    hr = this->device->CreateRenderTargetView(backBuffer.Get(), NULL, renderTargetView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log("Failed to create render target view.");
        return false;
    }

    this->deviceContext->OMSetRenderTargets(1, renderTargetView.GetAddressOf(), NULL);
    return true;
}
