#include "Graphics.h"
#include "WICTextureLoader.h"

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
    float bgcolor[4] = {0.7f, 0.85f, 1.0f, 1.0f};
    deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
                                         1.0f, 0);

    deviceContext->IASetInputLayout(vertexShader.GetInputLayout());
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);

    deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
    deviceContext->VSSetShader(vertexShader.GetShader(), nullptr, 0);

    deviceContext->OMSetBlendState(blendState.Get(), nullptr, 0xFFFFFFFF);

    deviceContext->PSSetShader(pixelShader.GetShader(), nullptr, 0);
    {
        gameObject.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerStateFront.Get());
        gameObject.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerState.Get());
    }

    int numPerRow = 10;
    float spacing = 3.5f;
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            DirectX::XMFLOAT3 pos(i * spacing, 0.0f, j * spacing);
            cube.setPosition(pos.x, pos.y, pos.z);
            cube.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerState.Get());
        }
    }

    int numPerRow2 = 10;
    float spacing2 = 3.5f;
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            DirectX::XMFLOAT3 pos(i * spacing, 0.0f, j * spacing);
            bloom.setPosition(pos.x, pos.y, pos.z);
            bloom.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerState.Get());
        }
    }

    // ground.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerStateFront.Get());
    ground.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerState.Get());

    // bloom.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerState.Get());

    swapChain->Present(0, 0);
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
        COM_ERROR_IF_FAILED(hr, "GetBuffer failed.");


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
        rasterizerDesc.CullMode = D3D11_CULL_MODE::D3D11_CULL_BACK;
        rasterizerDesc.FillMode = D3D11_FILL_MODE::D3D11_FILL_SOLID;
        hr = device->CreateRasterizerState(&rasterizerDesc, rasterizerState.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create rasterizer state.");

        CD3D11_RASTERIZER_DESC rasterizerDescFront(D3D11_DEFAULT);
        rasterizerDescFront.CullMode = D3D11_CULL_MODE::D3D11_CULL_FRONT;
        rasterizerDescFront.FillMode = D3D11_FILL_MODE::D3D11_FILL_SOLID;
        hr = device->CreateRasterizerState(&rasterizerDescFront, rasterizerStateFront.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create rasterizer state.");

        //Create blendState
        D3D11_BLEND_DESC blendDesc{};
        D3D11_RENDER_TARGET_BLEND_DESC rtbd{};
        rtbd.BlendEnable = true;
        rtbd.SrcBlend = D3D11_BLEND::D3D11_BLEND_SRC_ALPHA;
        rtbd.DestBlend = D3D11_BLEND::D3D11_BLEND_INV_SRC_ALPHA;
        rtbd.BlendOp = D3D11_BLEND_OP::D3D11_BLEND_OP_ADD;
        rtbd.SrcBlendAlpha = D3D11_BLEND::D3D11_BLEND_ONE;
        rtbd.DestBlendAlpha = D3D11_BLEND::D3D11_BLEND_ZERO;
        rtbd.BlendOpAlpha = D3D11_BLEND_OP::D3D11_BLEND_OP_ADD;
        rtbd.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE::D3D11_COLOR_WRITE_ENABLE_ALL;
        blendDesc.RenderTarget[0] = rtbd;
        hr = device->CreateBlendState(&blendDesc, blendState.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create blend state.");

        D3D11_SAMPLER_DESC sampDesc{};
        sampDesc.Filter = D3D11_FILTER_ANISOTROPIC;
        sampDesc.MaxAnisotropy = 16;
        sampDesc.MinLOD = 0.0f;
        sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
        sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        hr = device->CreateSamplerState(&sampDesc, samplerState.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create sampler state.");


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
            "TEXCOORD", 0, DXGI_FORMAT::DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_CLASSIFICATION::D3D11_INPUT_PER_VERTEX_DATA, 0
        },
    };

    UINT numElements = ARRAYSIZE(layout);

    if (!vertexShader.Initialize(device, L"shaders/shader_vs.cso", layout, numElements))
        return false;

    if (!pixelShader.Initialize(device, L"shaders/shader_ps.cso"))
        return false;
    return true;
}

bool Graphics::InitializeScene() {
    try {
        HRESULT hr = cb_vs_vertexshader.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        hr = cb_ps_pixelshader.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        if (!gameObject.Initialize("..\\data\\japanese-bar\\japanese-bar.obj", device.Get(), deviceContext.Get(), cb_vs_vertexshader, cb_ps_pixelshader))
            return false;
        if (!cube.Initialize("..\\data\\cube\\cube.obj", device.Get(), deviceContext.Get(), cb_vs_vertexshader, cb_ps_pixelshader))
            return false;
        if (!ground.Initialize("..\\data\\ground\\ground.obj", device.Get(), deviceContext.Get(), cb_vs_vertexshader, cb_ps_pixelshader))
            return false;
        if (!bloom.Initialize("..\\data\\BloomMagicWinx\\Model.obj", device.Get(), deviceContext.Get(), cb_vs_vertexshader, cb_ps_pixelshader))
            return false;
        camera.setPosition(-8.0f, 4.0f, 0.0f);
        camera.setProjectionValues(90.0f,
                                   (static_cast<float>(windowWidth)
                                    / static_cast<float>(windowHeight)),
                                   0.1f, 1000.0f);
        camera.RefreshCamera();

    } catch (COMException &e) {
        ErrorLogger::Log(e);
        return false;
    }
    return true;
}
