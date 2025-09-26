#include "Graphics.h"
#include "Vertex.h"

bool Graphics::Initialize(HWND hwnd, int width, int height) {
    windowWidth = width;
    windowHeight = height;
    if (!InitializeDirectX(hwnd)) {
        return false;
    };
    if (!InitializeShaders()) {
        return false;
    }
    if (!InitializeScene()) {
        return false;
    }
    return true;
}

void Graphics::Render() {
    float bgcolor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
                                         1.0f, 0);

    deviceContext->IASetInputLayout(vertexShader.GetInputLayout());
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);

    deviceContext->VSSetShader(vertexShader.GetShader(), nullptr, 0);
    deviceContext->RSSetState(rasterizerState.Get());
    model.DrawWithLoop(
        camera.getViewMatrix() * camera.getProjectionMatrix(),
        vertexShader,
        pixelShader1,
        pixelShader2
    );
    swapChain->Present(1, 0);
}

bool Graphics::InitializeDirectX(HWND hwnd) {
    try {
        std::vector<AdapterData> adapters = AdapterReader::GetAdapters();

        if (adapters.empty()) {
            ErrorLogger::Log("No IDXGI adapters found.");
            return false;
        }

        AdapterData bestAdapter = adapters[0];
        for (auto& adapter : adapters) {
            if (adapter.desc.DedicatedVideoMemory > bestAdapter.desc.DedicatedVideoMemory) {
                bestAdapter = adapter;
            }
        }

        DXGI_SWAP_CHAIN_DESC scd = {};
        scd.BufferDesc.Width = windowWidth;
        scd.BufferDesc.Height = windowHeight;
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
        hr = D3D11CreateDeviceAndSwapChain(bestAdapter.pAdapter,
                                           D3D_DRIVER_TYPE_UNKNOWN,
                                           nullptr, 0, nullptr, 0,
                                           D3D11_SDK_VERSION,
                                           &scd, swapChain.GetAddressOf(),
                                           device.GetAddressOf(),
                                           nullptr, deviceContext.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create swap chain.");

        Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
        hr = swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void **>(backBuffer.GetAddressOf()));
        if (FAILED(hr)) {
            ErrorLogger::Log("GetBuffer failed.");
            return false;
        }

        hr = device->CreateRenderTargetView(backBuffer.Get(), nullptr, renderTargetView.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create render target view.");

        D3D11_TEXTURE2D_DESC depthStencilDesc;
        depthStencilDesc.Width = windowWidth;
        depthStencilDesc.Height = windowHeight;
        depthStencilDesc.MipLevels = 1;
        depthStencilDesc.ArraySize = 1;
        depthStencilDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        depthStencilDesc.SampleDesc.Count = 1;
        depthStencilDesc.SampleDesc.Quality = 0;
        depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
        depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        depthStencilDesc.CPUAccessFlags = 0;
        depthStencilDesc.MiscFlags = 0;

        hr = device->CreateTexture2D(&depthStencilDesc, nullptr, depthStencilBuffer.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create depth stencil buffer.");

        hr = device->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr,
                                            depthStencilView.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create depth stencil view.");

        deviceContext->OMSetRenderTargets(1, renderTargetView.GetAddressOf(), depthStencilView.Get());

        D3D11_DEPTH_STENCIL_DESC depthstencildesc;
        ZeroMemory(&depthstencildesc, sizeof(D3D11_DEPTH_STENCIL_DESC));

        depthstencildesc.DepthEnable = true;
        depthstencildesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK::D3D11_DEPTH_WRITE_MASK_ALL;
        depthstencildesc.DepthFunc = D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS_EQUAL;

        hr = device->CreateDepthStencilState(&depthstencildesc, depthStencilState.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create depth stencil state.");

        D3D11_VIEWPORT viewport(0.0f, 0.0f, static_cast<float>(windowWidth),
            static_cast<float>(windowHeight), 0.0f, 1.0f);
        deviceContext->RSSetViewports(1, &viewport);


        CD3D11_RASTERIZER_DESC rasterizerDesc(D3D11_DEFAULT);
        rasterizerDesc.CullMode = D3D11_CULL_MODE::D3D11_CULL_NONE;
        hr = device->CreateRasterizerState(&rasterizerDesc, rasterizerState.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create rasterizer state.");

    } catch (COMException &e) {
        ErrorLogger::Log(e);
        return false;
    }
    return true;
}

bool Graphics::InitializeShaders() {
    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        {
            "POSITION", 0, DXGI_FORMAT::DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D11_INPUT_CLASSIFICATION::D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "COLOR", 0, DXGI_FORMAT::DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_CLASSIFICATION::D3D11_INPUT_PER_VERTEX_DATA, 0
        },
    };

    UINT numElements = ARRAYSIZE(layout);

    if (!vertexShader.Initialize(device, L"shaders/shader_vs.cso", layout, numElements))
        return false;

    if (!pixelShader1.Initialize(device, L"shaders/shader_ps1.cso"))
        return false;
    if (!pixelShader2.Initialize(device, L"shaders/shader_ps2.cso"))
        return false;
    return true;
}

bool Graphics::InitializeScene() {
    try {
        HRESULT hr = constantBuffer.Initialize(device.Get(), deviceContext.Get());

        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        if (!model.Initialize(device.Get(), deviceContext.Get(), constantBuffer))
            return false;

        camera.setPosition(0.0f, 0.0f, -2.0f);
        camera.setProjectionValues(90.0f,
                                   (static_cast<float>(windowWidth)
                                    / static_cast<float>(windowHeight)),
                                   0.1f, 1000.0f);
    } catch (COMException &e) {
        ErrorLogger::Log(e);
        return false;
    }
    return true;
}
