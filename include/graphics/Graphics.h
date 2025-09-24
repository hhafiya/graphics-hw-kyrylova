#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "Shaders.h"
#include "AdapterReader.h"
#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBufferTypes.h"
#include "ConstantBuffer.h"
#include "Camera.h"

class Graphics {
public:
    bool Initialize(HWND hWnd, int width, int height);

    void Render();

    Camera camera;

private:
    bool InitializeDirectX(HWND hWnd);

    bool InitializeShaders();

    bool InitializeScene();

    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;

    VertexShader vertexShader;
    PixelShader pixelShader;
    ConstantBuffer<CB_VS_vertexshader> constantBuffer;

    VertexBuffer<Vertex> vertexBuffer;
    IndexBuffer indicesBuffer;

    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;

    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;

    int windowWidth = 0;
    int windowHeight = 0;

};
#endif //GRAPHICS_H
