#include <d3d11.h>
#include <windows.h>
#include "Graphics.h"
#include "Pipeline.h"

#pragma comment(lib, "d3d11.lib")

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600

IDXGISwapChain* swapChain;
ID3D11Device* dev;
ID3D11DeviceContext* deviceContext;
ID3D11RenderTargetView* backbuffer;


void InitD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 1;
    sd.BufferDesc.Width = SCREEN_WIDTH;
    sd.BufferDesc.Height = SCREEN_HEIGHT;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.Windowed = TRUE;
    sd.SampleDesc.Count = 4;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    D3D11CreateDeviceAndSwapChain(nullptr,
                                  D3D_DRIVER_TYPE_HARDWARE,
                                  nullptr,
                                  NULL,
                                  nullptr,
                                  NULL,
                                  D3D11_SDK_VERSION,
                                  &sd,
                                  &swapChain,
                                  &dev,
                                  nullptr,
                                  &deviceContext);

    ID3D11Texture2D *pBackBuffer;
    swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);
    dev->CreateRenderTargetView(pBackBuffer, nullptr, &backbuffer);
    pBackBuffer->Release();

    deviceContext->OMSetRenderTargets(1, &backbuffer, nullptr);

    D3D11_VIEWPORT viewport;
    ZeroMemory(&viewport, sizeof(D3D11_VIEWPORT));
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    viewport.Width = SCREEN_WIDTH;
    viewport.Height = SCREEN_HEIGHT;

    deviceContext->RSSetViewports(1, &viewport);
}

void RenderFrame() {
    const float clearColor[4] = {1.0f, 0.85f, 0.88f, 1.0f};
    deviceContext->ClearRenderTargetView(backbuffer, clearColor);
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    deviceContext->IASetVertexBuffers(0, 1, &pVBuffer, &stride, &offset);

    deviceContext->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    deviceContext->Draw(3, 0);
    swapChain->Present(0, 0);
}

void CleanD3D() {
    swapChain->SetFullscreenState(FALSE, nullptr);
    if (backbuffer) backbuffer->Release();
    if (swapChain) swapChain->Release();
    if (dev) dev->Release();
    if (deviceContext) deviceContext->Release();
}
