#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "Shaders.h"
#include "AdapterReader.h"
#include "Camera.h"
#include "GameObject.h"
#include "MeshSystem.h"
#include "ConstantBuffer.h"

class Graphics {
public:
    bool Initialize(HWND hWnd, int width, int height);
    void Render();

    Camera camera;
    GameObject gameObject;
    GameObject cube;
    GameObject ground;
    GameObject bloom;
    GameObject cat;

    MeshSystem meshSystem;
    ShaderHandler shaderhndl;
    ShaderHandler shaderhndlnm;
    BufferHandler bufferhndl;
    std::vector<BatchResolver> bloomResolver;
    std::vector<BatchResolver> cubeResolver;
    std::vector<BatchResolver> catResolver;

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

    VertexShader vertexShaderMesh;

    ConstantBuffer<CB_VS_vertexshader> cb_vs_vertexshader;
    ConstantBuffer<CB_PS_pixelshader> cb_ps_pixelshader;
    ConstantBuffer<CB_VS_vertexshader> perFrameCB;
    ConstantBuffer<CB_PS_pixelshader> perFramePCB;

    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerStateFront;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;


    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;


    int windowWidth = 0;
    int windowHeight = 0;

};
#endif //GRAPHICS_H