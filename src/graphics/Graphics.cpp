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
    deviceContext->RSSetState(rasterizerState.Get());

    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);

    deviceContext->VSSetShader(vertexShader.GetShader(), NULL, 0);
    deviceContext->PSSetShader(pixelShader.GetShader(), NULL, 0);

    UINT offset = 0;

    //Update Constant Buffer
    XMMATRIX worldMatr = XMMatrixIdentity();

    constantBuffer.data.matr = worldMatr * camera.getViewMatrix() * camera.getProjectionMatrix();
    constantBuffer.data.matr = XMMatrixTranspose(constantBuffer.data.matr);
    if (!constantBuffer.ApplyChanges()) {
        return;
    }
    deviceContext->VSSetConstantBuffers(0, 1, constantBuffer.GetAddressOf());

    deviceContext->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), vertexBuffer.StridePtr(), &offset);
    deviceContext->IASetIndexBuffer(indicesBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
    deviceContext->DrawIndexed(indicesBuffer.BufferSize(), 0, 0);

    swapChain->Present(1, 0);
}

bool Graphics::InitializeDirectX(HWND hwnd) {
    std::vector<AdapterData> adapters = AdapterReader::GetAdapters();

    if (adapters.size() < 1) {
        ErrorLogger::Log("No IDXGI adapters found.");
        return false;
    }

    DXGI_SWAP_CHAIN_DESC scd;
    ZeroMemory(&scd, sizeof(scd));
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
    hr = D3D11CreateDeviceAndSwapChain(adapters[0].pAdapter,
                                       D3D_DRIVER_TYPE_UNKNOWN,
                                       NULL, NULL, NULL, 0,
                                       D3D11_SDK_VERSION,
                                       &scd, this->swapChain.GetAddressOf(),
                                       device.GetAddressOf(),
                                       NULL, deviceContext.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log("Failed to create swap chain.");
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    hr = swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void **>(backBuffer.GetAddressOf()));
    if (FAILED(hr)) {
        ErrorLogger::Log("GetBuffer failed.");
        return false;
    }

    hr = device->CreateRenderTargetView(backBuffer.Get(), NULL, renderTargetView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log("Failed to create render target view.");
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

    hr = device->CreateTexture2D(&depthStencilDesc, NULL, depthStencilBuffer.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create depth stencil buffer.");
        return false;
    }

    hr = device->CreateDepthStencilView(depthStencilBuffer.Get(), NULL,
                                        depthStencilView.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create depth stencil view.");
        return false;
    }

    deviceContext->OMSetRenderTargets(1, renderTargetView.GetAddressOf(), depthStencilView.Get());

    D3D11_DEPTH_STENCIL_DESC depthstencildesc;
    ZeroMemory(&depthstencildesc, sizeof(D3D11_DEPTH_STENCIL_DESC));

    depthstencildesc.DepthEnable = true;
    depthstencildesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK::D3D11_DEPTH_WRITE_MASK_ALL;
    depthstencildesc.DepthFunc = D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS_EQUAL;

    hr = device->CreateDepthStencilState(&depthstencildesc, depthStencilState.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create depth stencil state.");
        return false;
    }

    D3D11_VIEWPORT viewport;
    ZeroMemory(&viewport, sizeof(D3D11_VIEWPORT));

    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    viewport.Width = windowWidth;
    viewport.Height = windowHeight;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    this->deviceContext->RSSetViewports(1, &viewport);

    D3D11_RASTERIZER_DESC rasterizerDesc;
    ZeroMemory(&rasterizerDesc, sizeof(D3D11_RASTERIZER_DESC));

    rasterizerDesc.FillMode = D3D11_FILL_MODE::D3D11_FILL_SOLID;
    rasterizerDesc.CullMode = D3D11_CULL_MODE::D3D11_CULL_BACK;
    hr = device->CreateRasterizerState(&rasterizerDesc, rasterizerState.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create rasterizer state.");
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

    if (!pixelShader.Initialize(device, L"shaders/shader_ps.cso"))
        return false;
    return true;
}

bool Graphics::InitializeScene() {
    Vertex v[] =
    {
        Vertex(-0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f),
        Vertex(-0.5f, 0.5f, 0.0f, 1.0f, 1.0f, 0.0f),
        Vertex(0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 1.0f),
        Vertex(0.5f, -0.5f, 0.0f, 1.0f, 1.0f, 1.0f),
    };

    HRESULT hr = vertexBuffer.Initialize(device.Get(), v, ARRAYSIZE(v));
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create vertex buffer.");
        return false;
    }

    DWORD indices[] = {
        0, 1, 2,
        0, 2, 3
    };

    hr = indicesBuffer.Initialize(device.Get(), indices, ARRAYSIZE(indices));
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to create indices buffer.");
        return hr;
    }

    hr = constantBuffer.Initialize(device.Get(), this->deviceContext.Get());

    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize constant buffer.");
        return false;
    }

    camera.setPosition(0.0f, 0.0f, -2.0f);
    camera.setProjectionValues(90.0f,
                               (static_cast<float>(windowWidth)
                                / static_cast<float>(windowHeight)),
                               0.1f, 1000.0f);

    return true;
}
