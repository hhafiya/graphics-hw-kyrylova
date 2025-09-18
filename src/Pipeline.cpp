#include <d3d11.h>
#include <d3dcompiler.h>
#include <windows.h>
#include "Graphics.h"
#include "../include/Pipeline.h"

#pragma comment(lib, "d3dcompiler.lib")

ID3D11VertexShader* pVS;
ID3D11PixelShader* pPS;
ID3D11Buffer *pVBuffer;
ID3D11InputLayout *pLayout;
ID3D11RasterizerState* pRS;

void InitPipeline() {
    ID3D10Blob *VS, *PS, *errorBlob;
    HRESULT hr = D3DCompileFromFile(
        L"../shaders/shaders.hlsl",
        nullptr, nullptr,
        "VShader", "vs_4_0",
        0, 0,
        &VS, &errorBlob
    );

    if (FAILED(hr)) {
        if (errorBlob) {
            OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            errorBlob->Release();
        }
        return;
    }

    hr = D3DCompileFromFile(
        L"../shaders/shaders.hlsl",
        nullptr, nullptr,
        "PShader", "ps_4_0",
        0, 0,
        &PS, &errorBlob
    );

    if (FAILED(hr)) {
        if (errorBlob) {
            OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            errorBlob->Release();
        }
        return;
    }

    dev->CreateVertexShader(VS->GetBufferPointer(), VS->GetBufferSize(), nullptr, &pVS);
    dev->CreatePixelShader(PS->GetBufferPointer(), PS->GetBufferSize(), nullptr, &pPS);

    deviceContext->VSSetShader(pVS, nullptr, 0);
    deviceContext->PSSetShader(pPS, nullptr, 0);

    D3D11_INPUT_ELEMENT_DESC ied[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,   0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    dev->CreateInputLayout(ied, 2, VS->GetBufferPointer(), VS->GetBufferSize(), &pLayout);
    deviceContext->IASetInputLayout(pLayout);
}

void InitRasterizer()
{
    D3D11_RASTERIZER_DESC rd;
    ZeroMemory(&rd, sizeof(rd));

    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_BACK;
    rd.FrontCounterClockwise = false;
    rd.DepthClipEnable = true;

    dev->CreateRasterizerState(&rd, &pRS);
    deviceContext->RSSetState(pRS);
}

void InitGraphics() {
    Vertex vertices[3] = {
        { XMFLOAT3(0.0f, 0.5f, 0.0f),   XMFLOAT4(0, 0, 0, 1) },
        { XMFLOAT3(0.5f, -0.5f, 0.0f),  XMFLOAT4(0.5f, 0.5f, 0.5f, 1) },
        { XMFLOAT3(-0.5f, -0.5f, 0.0f), XMFLOAT4(0.5f, 0.5f, 0.5f, 1) }
    };
    D3D11_BUFFER_DESC bd;
    ZeroMemory(&bd, sizeof(bd));
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(Vertex) * 3;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    dev->CreateBuffer(&bd, nullptr, &pVBuffer);
    D3D11_MAPPED_SUBRESOURCE ms;
    deviceContext->Map(pVBuffer, NULL, D3D11_MAP_WRITE_DISCARD, NULL, &ms);
    memcpy(ms.pData, vertices, sizeof(vertices));
    deviceContext->Unmap(pVBuffer, NULL);
}