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

    if (!imguiManager.Initialize(hwnd, device.Get(), deviceContext.Get())) {
        return false;
    }

    return true;
}

void Graphics::ImGui() {
    imguiManager.Render(shadowMap, meshSystem, shadowBias,
                        exposureValue, gammaValue, tonemapMode);
}

void Graphics::PrepareSceneObjects() {
    // Non-instanced objects
    meshSystem.CreateNonInstanced(jinx, jinx.GetKeys(), cbSetNonInstanced);
    meshSystem.CreateNonInstanced(elysia, elysia.GetKeys(), cbSetNonInstanced);
    meshSystem.CreateNonInstanced(bar, bar.GetKeys(), cbSetNonInstanced);
    meshSystem.CreateNonInstanced(ground, ground.GetKeys(), cbSetNonInstanced);
    meshSystem.CreateNonInstanced(blackCat, blackCat.GetKeys(), cbSetNonInstanced);
    meshSystem.CreateNonInstanced(potion, potion.GetKeys(), cbSetNonInstanced);
    meshSystem.CreateNonInstanced(sqr, sqr.GetKeys(), cbSetNonInstanced);
    meshSystem.CreateNonInstanced(sqr2, sqr2.GetKeys(), cbSetNonInstanced);
    meshSystem.CreateNonInstanced(maomao, maomao.GetKeys(), cbSetNonInstanced);

    // Light
    meshSystem.CreateNonInstanced(spotlight, spotlight.GetKeys(), cbSetNonInstancedLight, 0);
    meshSystem.CreateNonInstanced(dirlight, dirlight.GetKeys(), cbSetNonInstancedLight, 1);
    meshSystem.CreateNonInstanced(pointlight1, pointlight1.GetKeys(), cbSetNonInstancedLight, 2);
    meshSystem.CreateNonInstanced(pointlight2, pointlight1.GetKeys(), cbSetNonInstancedLight, 3);
    meshSystem.CreateNonInstanced(pointlight3, pointlight1.GetKeys(), cbSetNonInstancedLight, 4);

    // Instanced objects
    meshSystem.CreateInstancedGrid(cat, cat.GetKeys(), 5, 5, 5, 5, cbSetInstanced);
    meshSystem.CreateInstancedGrid(cube, cube.GetKeys(), 5, 5, 25, 5, cbSetInstanced);
}

void Graphics::Update(float deltaTime) {
    // Update all animated game objects
    jinx.UpdateAnimation(deltaTime);
    blackCat.UpdateAnimation(deltaTime);
    // Add other animated objects here...
}

void Graphics::RenderDepthPass() {
    // light view-projection matrix
    DirectX::XMFLOAT3 sceneCenter = {0.0f, 0.0f, 0.0f};
    DirectX::XMFLOAT4X4 lightLVP = dirlight.GetLightViewProjMatrixOrtho(
        150.0f, 150.0f,
        0.01f, 1000.0f,
        sceneCenter
    );

    shadowMap.SetLightViewProj(lightLVP);

    DirectX::XMMATRIX lvp = DirectX::XMLoadFloat4x4(&lightLVP);
    DirectX::XMStoreFloat4x4(&cBuffers.shadowCB.data.lightViewProj, DirectX::XMMatrixTranspose(lvp));

    cBuffers.shadowCB.data.shadowBias = shadowBias;
    cBuffers.shadowCB.data.lightDir = dirlight.GetDirection();
    cBuffers.shadowCB.data.shadowMode = static_cast<int>(shadowMap.GetShadowMode());
    cBuffers.shadowCB.data.shadowMapWidth = static_cast<float>(shadowMap.GetWidth());
    cBuffers.shadowCB.data.shadowMapHeight = static_cast<float>(shadowMap.GetHeight());
    cBuffers.shadowCB.ApplyChanges();

    shadowMap.ClearShaderResource(deviceContext.Get(), 1, 1);

    shadowMap.SetViewport(deviceContext.Get());
    shadowMap.SetRenderTarget(deviceContext.Get());
    shadowMap.ClearRenderTarget(deviceContext.Get());

    deviceContext->RSSetState(shadowRasterizerState.Get());
    deviceContext->PSSetConstantBuffers(2, 1, cBuffers.shadowCB.GetAddressOf());

    meshSystem.RenderDepthOnly(shadowMap, &shaderhndl_shadow, &shaderhndl_shadow_mesh);
    deviceContext->RSSetState(rasterizerState.Get());
}

void Graphics::RenderMainPass() {
    ID3D11RenderTargetView *hdrRtv = hdrRenderTargetView.Get();
    deviceContext->OMSetRenderTargets(1, &hdrRtv, depthStencilView.Get());
    SetMainViewport();

    float bgcolor[4] = {0.0f, 0.0f, 0.15f, 1.0f};
    deviceContext->ClearRenderTargetView(hdrRenderTargetView.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);
    deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
    deviceContext->RSSetState(rasterizerState.Get());

    // Render skybox
    DirectX::XMMATRIX view = camera.GetViewMatrix();
    DirectX::XMMATRIX proj = camera.GetProjectionMatrix();
    DirectX::XMMATRIX viewProj = view * proj;
    skyBox.Render(deviceContext.Get(), depthWriteOffState.Get(), view, proj);

    // Setup lighting
    cBuffers.ResetLightCounts();
    DirectX::XMFLOAT3 camPos{};
    DirectX::XMStoreFloat3(&camPos, camera.GetPositionVector());

    for (const auto &light: lights) {
        light->SetSpecularData(cBuffers.pixelCB, camPos);
        light->ApplyToBuffers(cBuffers.lightCB, cBuffers.pixelCB, camPos);
    }

    cBuffers.lightCB.ApplyChanges();
    cBuffers.pixelCB.ApplyChanges();

    deviceContext->PSSetConstantBuffers(0, 1, cBuffers.pixelCB.GetAddressOf());
    deviceContext->PSSetConstantBuffers(1, 1, cBuffers.lightCB.GetAddressOf());

    cBuffers.vcbViewProj.data.matr = DirectX::XMMatrixTranspose(viewProj);
    cBuffers.vcbViewProj.ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, cBuffers.vcbViewProj.GetAddressOf());

    // Set shadow map
    shadowMap.SetShaderResource(deviceContext.Get(), 6, shadowMap.GetShadowMode());

    // Render scene
    meshSystem.RenderNonInstanced();
    meshSystem.RenderInstanced();

    deviceContext->RSSetState(transparentRasterizerState.Get());
    meshSystem.RenderTransparent();

    // Apply tonemapping
    ID3D11RenderTargetView *backBufferRtv = renderTargetView.Get();
    deviceContext->OMSetRenderTargets(1, &backBufferRtv, nullptr);

    cBuffers.tonemapCB.data.exposure = exposureValue;
    cBuffers.tonemapCB.data.gamma = gammaValue;
    cBuffers.tonemapCB.data.tonemapMode = tonemapMode;
    cBuffers.tonemapCB.ApplyChanges();

    deviceContext->VSSetShader(vertexShaderFullscreen.GetShader(), nullptr, 0);
    deviceContext->PSSetShader(pixelShaderTonemap.GetShader(), nullptr, 0);
    deviceContext->PSSetConstantBuffers(0, 1, cBuffers.tonemapCB.GetAddressOf());
    deviceContext->PSSetShaderResources(0, 1, hdrShaderResourceView.GetAddressOf());
    deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());

    deviceContext->IASetInputLayout(nullptr);
    deviceContext->Draw(3, 0);

    ID3D11ShaderResourceView *nullSRV = nullptr;
    deviceContext->PSSetShaderResources(0, 1, &nullSRV);
}

void Graphics::Render() {
    PrepareSceneObjects();
    RenderDepthPass();
    RenderMainPass();

    ImGui();
    swapChain->Present(0, 0);
}

bool Graphics::InitializeDirectX(HWND hwnd) {
    std::vector<AdapterData> adapters = AdapterReader::GetAdapters();

    if (adapters.empty()) {
        ErrorLogger::Log("No IDXGI adapters found.");
        return false;
    }

    AdapterData bestAdapter = adapters[0];
    for (auto &adapter: adapters) {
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
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create swap chain.");
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    hr = swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void **>(backBuffer.GetAddressOf()));
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "GetBuffer failed.");
        return false;
    }

    hr = device->CreateRenderTargetView(backBuffer.Get(), nullptr, renderTargetView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create render target view.");
        return false;
    }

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
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create depth stencil buffer.");
        return false;
    }

    hr = device->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr,
                                        depthStencilView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create depth stencil view.");
        return false;
    }

    deviceContext->OMSetRenderTargets(1, renderTargetView.GetAddressOf(), depthStencilView.Get());

    D3D11_DEPTH_STENCIL_DESC depthstencildesc{};
    depthstencildesc.DepthEnable = true;
    depthstencildesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK::D3D11_DEPTH_WRITE_MASK_ALL;
    depthstencildesc.DepthFunc = D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS_EQUAL;

    hr = device->CreateDepthStencilState(&depthstencildesc, depthStencilState.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create depth stencil state.");
        return false;
    }

    D3D11_DEPTH_STENCIL_DESC dsDescTransparent{};
    dsDescTransparent.DepthEnable = true;
    dsDescTransparent.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsDescTransparent.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    dsDescTransparent.StencilEnable = FALSE;
    hr = device->CreateDepthStencilState(&dsDescTransparent, depthWriteOffState.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create depth stencil state.");
        return false;
    }

    CD3D11_RASTERIZER_DESC rasterizerDesc(D3D11_DEFAULT);
    rasterizerDesc.CullMode = D3D11_CULL_MODE::D3D11_CULL_BACK;
    rasterizerDesc.FillMode = D3D11_FILL_MODE::D3D11_FILL_SOLID;
    hr = device->CreateRasterizerState(&rasterizerDesc, rasterizerState.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create rasterizer state.");
        return false;
    }

    CD3D11_RASTERIZER_DESC transparentRasterizerDesc(D3D11_DEFAULT);
    transparentRasterizerDesc.CullMode = D3D11_CULL_NONE;
    transparentRasterizerDesc.FillMode = D3D11_FILL_SOLID;
    hr = device->CreateRasterizerState(&transparentRasterizerDesc,
                                       transparentRasterizerState.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create transparent rasterizer state.");
        return false;
    }

    D3D11_RASTERIZER_DESC shadowRasterizerDesc{};
    shadowRasterizerDesc.FillMode = D3D11_FILL_SOLID;
    shadowRasterizerDesc.CullMode = D3D11_CULL_BACK;
    shadowRasterizerDesc.FrontCounterClockwise = FALSE;
    shadowRasterizerDesc.DepthBias = 100;
    shadowRasterizerDesc.DepthBiasClamp = 0.0f;
    shadowRasterizerDesc.SlopeScaledDepthBias = 0.5f;
    shadowRasterizerDesc.DepthClipEnable = TRUE;
    shadowRasterizerDesc.ScissorEnable = FALSE;
    shadowRasterizerDesc.MultisampleEnable = FALSE;
    shadowRasterizerDesc.AntialiasedLineEnable = FALSE;
    hr = device->CreateRasterizerState(&shadowRasterizerDesc, shadowRasterizerState.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create rasterizer state.");
        return false;
    }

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
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create blend state.");
        return false;
    }
    meshSystem.SetStates(depthStencilState.Get(), depthWriteOffState.Get(), blendState.Get());

    SetMainViewport();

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
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create sampler state.");
        return false;
    }
    return true;
}

bool Graphics::InitializeHDRRenderTarget() {
    // Create HDR texture (16-bit float per channel)
    D3D11_TEXTURE2D_DESC hdrTextureDesc = {};
    hdrTextureDesc.Width = windowWidth;
    hdrTextureDesc.Height = windowHeight;
    hdrTextureDesc.MipLevels = 1;
    hdrTextureDesc.ArraySize = 1;
    hdrTextureDesc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; // HDR format
    hdrTextureDesc.SampleDesc.Count = 1;
    hdrTextureDesc.SampleDesc.Quality = 0;
    hdrTextureDesc.Usage = D3D11_USAGE_DEFAULT;
    hdrTextureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    hdrTextureDesc.CPUAccessFlags = 0;
    hdrTextureDesc.MiscFlags = 0;

    HRESULT hr = device->CreateTexture2D(&hdrTextureDesc, nullptr, hdrRenderTarget.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create HDR render target texture.");
        return false;
    }

    // Create render target view
    hr = device->CreateRenderTargetView(hdrRenderTarget.Get(), nullptr, hdrRenderTargetView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create HDR render target view.");
        return false;
    }

    // Create shader resource view
    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = hdrTextureDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;
    srvDesc.Texture2D.MostDetailedMip = 0;

    hr = device->CreateShaderResourceView(hdrRenderTarget.Get(), &srvDesc, hdrShaderResourceView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create HDR shader resource view.");
        return false;
    }

    return true;
}

void Graphics::SetMainViewport() {
    D3D11_VIEWPORT viewport(0.0f, 0.0f, static_cast<float>(windowWidth),
                            static_cast<float>(windowHeight), 0.0f, 1.0f);
    deviceContext->RSSetViewports(1, &viewport);
}

bool Graphics::InitializeShaders() {
    D3D11_INPUT_ELEMENT_DESC layout_mesh[] =
    {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
            D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "BITANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
            D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "INSTANCEWORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
    };


    if (!vertexShaderMesh.Initialize(device, L"shaders/shader_vs_mesh.cso", layout_mesh, ARRAYSIZE(layout_mesh))) {
        ErrorLogger::Log("Vertex shader mesh is not initialized.");
        return false;
    }

    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BITANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BONEIDS", 0, DXGI_FORMAT_R32G32B32A32_UINT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"WEIGHTS", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };


    if (!vertexShader.Initialize(device, L"shaders/shader_vs.cso", layout, ARRAYSIZE(layout))) {
        ErrorLogger::Log("Vertex shader is not initialized.");
        return false;
    }

    // D3D11_INPUT_ELEMENT_DESC shadowLayout[] =
    // {
    //     { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    //     { "BONEIDS",  0, DXGI_FORMAT_R32G32B32A32_UINT,  0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    //     { "WEIGHTS",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    // };


    if (!vertexShader_depthOnly.Initialize(device, L"shaders/shader_vs_depthOnly.cso", layout, ARRAYSIZE(layout))) {
        ErrorLogger::Log("Vertex depth only shader is not initialized.");
        return false;
    }

    D3D11_INPUT_ELEMENT_DESC shadowLayout_mesh[] =
    {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "INSTANCEWORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
    };

    if (!vertexShader_depthOnlyMesh.Initialize(device, L"shaders/shader_vs_depthOnlyMesh.cso", shadowLayout_mesh,
                                               ARRAYSIZE(shadowLayout_mesh))) {
        ErrorLogger::Log("Vertex depth only mesh shader is not initialized.");
        return false;
    }

    D3D11_INPUT_ELEMENT_DESC layout_sky[] =
    {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
    };

    if (!vertexShaderSky.Initialize(device, L"shaders/sky_vs.cso", layout_sky, ARRAYSIZE(layout_sky))) {
        ErrorLogger::Log("Vertex shader sky is not initialized.");
        return false;
    }

    if (!pixelShader.Initialize(device, L"shaders/shader_ps.cso")) {
        ErrorLogger::Log("Pixel shader is not initialized.");
        return false;
    }
    if (!pixelShaderNoLight.Initialize(device, L"shaders/shader_ps_no_light.cso")) {
        ErrorLogger::Log("Pixel shader no light is not initialized.");
        return false;
    }

    if (!pixelShaderSky.Initialize(device, L"shaders/sky_ps.cso")) {
        ErrorLogger::Log("Pixel shader sky is not initialized.");
        return false;
    }

    shaderhndl_mesh.vertexShader = vertexShaderMesh.GetShader();
    shaderhndl_mesh.pixelShader = pixelShader.GetShader();
    shaderhndl_mesh.inputLayout = vertexShaderMesh.GetInputLayout();

    shaderhndl.vertexShader = vertexShader.GetShader();
    shaderhndl.pixelShader = pixelShader.GetShader();
    shaderhndl.inputLayout = vertexShader.GetInputLayout();

    shaderhndl_nolight.vertexShader = vertexShader.GetShader();
    shaderhndl_nolight.pixelShader = pixelShaderNoLight.GetShader();
    shaderhndl_nolight.inputLayout = vertexShader.GetInputLayout();

    shaderhndl_shadow.vertexShader = vertexShader_depthOnly.GetShader();
    shaderhndl_shadow.inputLayout = vertexShader_depthOnly.GetInputLayout();

    shaderhndl_shadow_mesh.vertexShader = vertexShader_depthOnlyMesh.GetShader();
    shaderhndl_shadow_mesh.inputLayout = vertexShader_depthOnlyMesh.GetInputLayout();

    shaderhndl_sky.vertexShader = vertexShaderSky.GetShader();
    shaderhndl_sky.pixelShader = pixelShaderSky.GetShader();
    shaderhndl_sky.inputLayout = vertexShaderSky.GetInputLayout();

    // Fullscreen vertex shader (no input layout needed for fullscreen triangle)
    D3D11_INPUT_ELEMENT_DESC dummyLayout[] =
    {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0}
    };

    if (!vertexShaderFullscreen.Initialize(device, L"shaders/shader_vs_fullscreen.cso", dummyLayout,
                                           ARRAYSIZE(dummyLayout))) {
        ErrorLogger::Log("Fullscreen vertex shader failed to initialize.");
        return false;
    }

    // Tonemapping pixel shader
    if (!pixelShaderTonemap.Initialize(device, L"shaders/shader_ps_tonemap.cso")) {
        ErrorLogger::Log("Tonemapping pixel shader failed to initialize.");
        return false;
    }

    return true;
}

bool Graphics::InitializeScene() {
    HRESULT hr = cBuffers.vcbWorld.Initialize(device.Get(), deviceContext.Get());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize vertex constant buffer.");
        return false;
    }

    if (!meshSystem.Initialize(device.Get(), deviceContext.Get())) {
        ErrorLogger::Log(hr, "Failed to initialize mesh system.");
        return false;
    }

    if (!shadowMap.Initialize(device.Get(), 2048, 2048)) {
        ErrorLogger::Log(hr, "Failed to initialize shadow map.");
        return false;
    }

    if (!skyBox.Initialize(device.Get(), deviceContext.Get(), shaderhndl_sky)) {
        ErrorLogger::Log("Failed to initialize CubeMap");
    }

    hr = cBuffers.vcbViewProj.Initialize(device.Get(), deviceContext.Get());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize vertex constant buffer.");
        return false;
    }

    hr = cBuffers.pixelCB.Initialize(device.Get(), deviceContext.Get());
    if (FAILED(hr)) return false;
    cBuffers.pixelCB.data.ambientIntensity = 0.1f;
    cBuffers.pixelCB.data.ambientColor = {1.0f, 1.0f, 1.0f};

    hr = cBuffers.lightCB.Initialize(device.Get(), deviceContext.Get());
    if (FAILED(hr)) return false;

    hr = cBuffers.emissionCB.Initialize(device.Get(), deviceContext.Get());
    if (FAILED(hr)) return false;

    hr = cBuffers.shadowCB.Initialize(device.Get(), deviceContext.Get());
    if (FAILED(hr)) return false;

    hr = cBuffers.tonemapCB.Initialize(device.Get(), deviceContext.Get());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize tonemap constant buffer.");
        return false;
    }

    // hr = cBuffers.boneCB.Initialize(device. Get(), deviceContext.Get());
    // if (FAILED(hr)) {
    //     ErrorLogger::Log(hr, "Failed to initialize bone constant buffer.");
    //     return false;
    // }
    //
    // hr = cBuffers.animInfoCB.Initialize(device.Get(), deviceContext.Get());
    // if (FAILED(hr)) {
    //     ErrorLogger::Log(hr, "Failed to initialize animation info constant buffer.");
    //     return false;
    // }


    if (!InitializeHDRRenderTarget()) {
        return false;
    }

    // ..\\data\\Jinx\\jinx2.fbx
    // ..\\data\\anim\\scene.gltf
    if (!jinx.Initialize(R"(..\\data\\squid\\scene.gltf)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                         cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!bar.Initialize(R"(..\\data\\japanese-bar\\Untitled.obj)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                        cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!cube.Initialize(R"(..\\data\\cube\\cube.obj)", device.Get(), deviceContext.Get(), cBuffers.vcbViewProj,
                         cBuffers.pixelCB, &meshSystem, &shaderhndl_mesh))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!ground.Initialize(R"(..\\data\\ground\\ground.obj)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                           cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!cat.Initialize(R"(..\\data\\cat\\cat.obj)", device.Get(), deviceContext.Get(), cBuffers.vcbViewProj,
                        cBuffers.pixelCB, &meshSystem, &shaderhndl_mesh))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!elysia.Initialize(R"(..\\data\\Elysia\\Untitled.obj)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                           cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!blackCat.Initialize(R"(..\\data\\repo\\scene.gltf)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                             cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!sqr.Initialize(R"(..\\data\\Test\\sqr.obj)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                        cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!sqr2.Initialize(R"(..\\data\\Test\\sqr2.obj)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                         cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!potion.Initialize(R"(..\\data\\bots\\scene.gltf)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                           cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");
    if (!maomao.Initialize(R"(..\\data\\MaoMao\\MaoMao.obj)", device.Get(), deviceContext.Get(), cBuffers.vcbWorld,
                           cBuffers.pixelCB, &meshSystem, &shaderhndl))
        ErrorLogger::Log("BlackCat is not initialized.");

    if (!spotlight.Initialize(device.Get(), deviceContext.Get(), cBuffers.vcbWorld, cBuffers.pixelCB, &meshSystem,
                              &shaderhndl_nolight))
        ErrorLogger::Log("Light 0 is not initialized.");
    if (!dirlight.Initialize(device.Get(), deviceContext.Get(), cBuffers.vcbWorld, cBuffers.pixelCB, &meshSystem,
                             &shaderhndl_nolight))
        ErrorLogger::Log("Light 1 is not initialized.");
    if (!pointlight1.Initialize(device.Get(), deviceContext.Get(), cBuffers.vcbWorld, cBuffers.pixelCB, &meshSystem,
                                &shaderhndl_nolight))
        ErrorLogger::Log("Light 1 is not initialized.");
    if (!pointlight2.Initialize(device.Get(), deviceContext.Get(), cBuffers.vcbWorld, cBuffers.pixelCB, &meshSystem,
                                &shaderhndl_nolight))
        ErrorLogger::Log("Light 1 is not initialized.");
    if (!pointlight3.Initialize(device.Get(), deviceContext.Get(), cBuffers.vcbWorld, cBuffers.pixelCB, &meshSystem,
                                &shaderhndl_nolight))
        ErrorLogger::Log("Light 1 is not initialized.");

    spotlight.SetIntensity(4.95f);
    spotlight.SetSpecularIntensity(1.0f);
    spotlight.SetSpecularPower(32.0f);

    dirlight.SetIntensity(1.0);
    dirlight.SetSpecularIntensity(1.0f);
    dirlight.SetSpecularPower(32.0f);
    dirlight.SetColor(0.4f, 0.4f, 0.8f);

    pointlight1.SetIntensity(1.0f);
    pointlight1.SetSpecularIntensity(2.0f);
    pointlight1.SetSpecularPower(128.0f);
    pointlight1.SetColor(1.0f, 0.2f, 0.2f);

    pointlight2.SetIntensity(10.0f);
    pointlight2.SetSpecularIntensity(2.0f);
    pointlight2.SetSpecularPower(128.0f);
    pointlight2.SetColor(1.0f, 0.2f, 0.5f);
    pointlight2.SetAttenuation(0.2f, 0.2f, 0.2f);

    pointlight3.SetIntensity(15.0f);
    pointlight3.SetSpecularIntensity(2.0f);
    pointlight3.SetSpecularPower(128.0f);
    pointlight3.SetColor(0.0f, 1.0f, 0.2f);
    pointlight3.SetAttenuation(0.1f, 0.09f, 0.02f);

    lights.push_back(&spotlight);
    lights.push_back(&dirlight);
    lights.push_back(&pointlight1);
    lights.push_back(&pointlight2);
    lights.push_back(&pointlight3);

    cbSetInstanced.vertextConstantBuf = &cBuffers.vcbViewProj;
    cbSetInstanced.pixelConstantBuf = &cBuffers.pixelCB;

    cbSetNonInstanced.vertextConstantBuf = &cBuffers.vcbWorld;
    cbSetNonInstanced.pixelConstantBuf = &cBuffers.pixelCB;

    cbSetNonInstancedLight.vertextConstantBuf = &cBuffers.vcbWorld;
    cbSetNonInstancedLight.emissionConstantBuf = &cBuffers.emissionCB;

    meshSystem.SetLights(&lights);

    camera.SetPosition(0.0f, 5.0f, 0.0f);
    camera.SetProjectionValues(90.0f, (static_cast<float>(windowWidth)
                                       / static_cast<float>(windowHeight)),
                               0.1f, 1000.0f);
    camera.RefreshCamera();

    return true;
}
