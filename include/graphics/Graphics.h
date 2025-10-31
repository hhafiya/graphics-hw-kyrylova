#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "Shaders.h"
#include "AdapterReader.h"
#include "Camera.h"
#include "GameObject.h"
#include "MeshSystem.h"
#include "ConstantBuffer.h"
#include "Light.h"

class Graphics {
public:
    bool Initialize(HWND hWnd, int width, int height);
    void Render();

    Camera camera;
    GameObject bar;
    GameObject cube;
    GameObject ground;
    GameObject cat;
    GameObject elysia;

    std::vector<Light> lights;

    MeshSystem meshSystem;

    ShaderProgram shaderhndl_mesh;
    ShaderProgram shaderhndl;
    ShaderProgram shaderhndl_nolight;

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
    PixelShader pixelShaderNoLight;

    VertexShader vertexShaderMesh;

    ConstantBuffer<CB_VS_vertexshader> vcbViewProj{};
    ConstantBuffer<CB_PS_pixelshader> pcb{};
    ConstantBuffer<CB_VS_vertexshader> vcbWorld{};

    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerStateFront;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;

    ConstantBufferSet cbSetInstanced{};
    ConstantBufferSet cbSetNonInstanced{};


    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;


    int windowWidth = 0;
    int windowHeight = 0;

};
#endif //GRAPHICS_H