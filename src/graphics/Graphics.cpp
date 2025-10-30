#include "Graphics.h"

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
    float bgcolor[4] = {0.0f, 0.0f, 0.15f, 1.0f};
    deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
                                         1.0f, 0);
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);
    deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
    deviceContext->OMSetBlendState(blendState.Get(), nullptr, 0xFFFFFFFF);

    pcb.data.dynamycLightColor = light.lightColor;
    pcb.data.dynamycLightIntensity = light.lightStrength;
    pcb.data.dynamycLightPosition = light.getPositionFloat3();
    pcb.data.dynamicLightAttenuation_A = light.attenuation_a;
    pcb.data.dynamicLightAttenuation_B = light.attenuation_b;
    pcb.data.dynamicLightAttenuation_C = light.attenuation_c;
    pcb.ApplyChanges();
    deviceContext->PSSetConstantBuffers(0, 1, pcb.GetAddressOf());

    DirectX::XMMATRIX viewProj = camera.getViewMatrix() * camera.getProjectionMatrix();
    //b0
    vcbViewProj.data.matr = DirectX::XMMatrixTranspose(viewProj);
    vcbViewProj.ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, vcbViewProj.GetAddressOf());

    DirectX::XMMATRIX worldMatr = elysia.GetWorldMatrix();
    DirectX::XMFLOAT4X4 worldFloat4x4;
    DirectX::XMStoreFloat4x4(&worldFloat4x4, worldMatr);
    for (auto &key : elysia.GetKeys()) {
        meshSystem.AddNonInstanced(key, worldFloat4x4, cbSetNonInstanced);
    }

    DirectX::XMMATRIX worldMatr2 = gameObject.GetWorldMatrix();
    DirectX::XMFLOAT4X4 worldFloat4x42;
    DirectX::XMStoreFloat4x4(&worldFloat4x42, worldMatr2);
    for (auto &key : gameObject.GetKeys()) {
        meshSystem.AddNonInstanced(key, worldFloat4x42, cbSetNonInstanced);
    }
    meshSystem.AddInstancesGrid(cat, cat.GetKeys(), 5, 2, 10, 6.5f, cbSetInstanced);

    DirectX::XMMATRIX worldMatr3 = ground.GetWorldMatrix();
    DirectX::XMFLOAT4X4 worldFloat4x43;
    DirectX::XMStoreFloat4x4(&worldFloat4x43, worldMatr3);
    for (auto &key : ground.GetKeys()) {
        meshSystem.AddNonInstanced(key, worldFloat4x43, cbSetNonInstanced);
    }

    DirectX::XMMATRIX worldMatr4 = light.GetWorldMatrix();
    DirectX::XMFLOAT4X4 worldFloat4x44;
    DirectX::XMStoreFloat4x4(&worldFloat4x44, worldMatr4);
    for (auto &key : light.GetKeys()) {
        meshSystem.AddNonInstanced(key, worldFloat4x44, cbSetNonInstanced);
    }

    meshSystem.DrawNonInstanced();
    meshSystem.AddInstancesGrid(cube, cube.GetKeys(), 5, 2, 10, 6.5f, cbSetInstanced);

    meshSystem.DrawInstanced();

    // {
    //     gameObject.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerStateFront.Get());
    //     gameObject.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerState.Get());
    // }
    //
    // // mesh system
    // deviceContext->VSSetShader(vertexShaderMesh.GetShader(), nullptr, 0);
    // deviceContext->IASetInputLayout(vertexShaderMesh.GetInputLayout());
    //
    // meshSystem.AddInstancesGrid(cat, cat.GetResolvers(), 5, 2, 10, 6.5f);
    // meshSystem.AddInstancesGrid(cube, cube.GetResolvers(), 4, 3, 9, 4.5f);
    //
    // meshSystem.RenderAll();
    //
    //light
    // {
    //     deviceContext->VSSetShader(vertexShader.GetShader(), nullptr, 0);
    //     deviceContext->IASetInputLayout(vertexShader.GetInputLayout());
    //     deviceContext->PSSetShader(pixelShaderNoLight.GetShader(), nullptr, 0);
    //     light.Draw(camera.getViewMatrix() * camera.getProjectionMatrix(), rasterizerState.Get());
    // }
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

    D3D11_INPUT_ELEMENT_DESC layout_mesh[] =
{
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },

        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },

        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0 },

        { "INSTANCEWORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0,
          D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INSTANCEWORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16,
          D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INSTANCEWORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32,
          D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INSTANCEWORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48,
          D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };

    UINT numElements = ARRAYSIZE(layout_mesh);

    if (!vertexShaderMesh.Initialize(device, L"shaders/shader_vs_mesh.cso", layout_mesh, numElements))
        return false;

    D3D11_INPUT_ELEMENT_DESC layout[] =
{
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },

        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };

    numElements = ARRAYSIZE(layout);

    if (!vertexShader.Initialize(device, L"shaders/shader_vs.cso", layout, numElements))
        return false;
    if (!pixelShader.Initialize(device, L"shaders/shader_ps.cso"))
        return false;
    if (!pixelShaderNoLight.Initialize(device, L"shaders/shader_ps_no_light.cso"))
        return false;

    shaderhndl_mesh.vertexShader = vertexShaderMesh.GetShader();
    shaderhndl_mesh.pixelShader = pixelShader.GetShader();
    shaderhndl_mesh.inputLayout = vertexShaderMesh.GetInputLayout();

    shaderhndl.vertexShader = vertexShader.GetShader();
    shaderhndl.pixelShader = pixelShader.GetShader();
    shaderhndl.inputLayout = vertexShader.GetInputLayout();

    shaderhndl_nolight.vertexShader = vertexShader.GetShader();
    shaderhndl_nolight.pixelShader = pixelShaderNoLight.GetShader();
    shaderhndl_nolight.inputLayout = vertexShader.GetInputLayout();

    return true;
}

bool Graphics::InitializeScene() {
    try {
        HRESULT hr = vcbWorld.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        if (!meshSystem.Initialize(device.Get(), deviceContext.Get())) {
            return false;
        }
        hr = vcbViewProj.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize shared vertex constant buffer.");

        hr = pcb.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        pcb.data.lightColor = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f);
        pcb.data.lightIntensity = 0.1f;

        if (!gameObject.Initialize("..\\data\\japanese-bar\\japanese-bar.obj", device.Get(), deviceContext.Get(), vcbWorld, pcb, &meshSystem, &shaderhndl))
            ErrorLogger::Log( "Model is not initialized.");
        if (!cube.Initialize("..\\data\\cube\\cube.obj", device.Get(), deviceContext.Get(), vcbViewProj, pcb, &meshSystem, &shaderhndl_mesh))
            ErrorLogger::Log( "Model is not initialized.");
        if (!ground.Initialize("..\\data\\ground\\ground.obj", device.Get(), deviceContext.Get(), vcbWorld, pcb, &meshSystem, &shaderhndl))
            ErrorLogger::Log( "Model is not initialized.");
        if (!cat.Initialize("..\\data\\cat\\cat.obj", device.Get(), deviceContext.Get(), vcbViewProj, pcb, &meshSystem, &shaderhndl_mesh))
            ErrorLogger::Log( "Model is not initialized.");
        if (!elysia.Initialize("..\\data\\Elysia\\Untitled.obj", device.Get(), deviceContext.Get(), vcbWorld, pcb, &meshSystem, &shaderhndl))
            ErrorLogger::Log( "Model is not initialized.");
        if (!light.Initialize(device.Get(), deviceContext.Get(), vcbWorld, pcb, &meshSystem, &shaderhndl_nolight))
            ErrorLogger::Log( "Light is not initialized.");

        cbSetInstanced.vertextConstantBuf = &vcbViewProj;
        cbSetInstanced.pixelConstantBuf = &pcb;

        cbSetNonInstanced.vertextConstantBuf = &vcbWorld;
        cbSetNonInstanced.pixelConstantBuf = &pcb;

        camera.setPosition(0.0f, 5.0f, 0.0f);
        camera.setProjectionValues(90.0f,(static_cast<float>(windowWidth)
                                    / static_cast<float>(windowHeight)),
                                   0.1f, 1000.0f);
        camera.RefreshCamera();

    } catch (COMException &e) {
        ErrorLogger::Log(e);
        return false;
    }
    return true;
}