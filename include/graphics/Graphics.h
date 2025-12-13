#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "Shaders.h"
#include "AdapterReader.h"
#include "Camera.h"
#include "GameObject.h"
#include "MeshSystem.h"
#include "ConstantBuffer.h"
#include "Light.h"
#include "SkyBox.h"
#include "ImguiManager.h"

struct ConstantBuffers {
    ConstantBuffer<CB_VS_BoneBuffer> boneCB{};
    ConstantBuffer<CB_VS_AnimationInfo> animInfoCB{};
    ConstantBuffer<CB_VS_vertexshader> vcbViewProj{};
    ConstantBuffer<CB_VS_vertexshader> vcbWorld{};
    ConstantBuffer<CB_PS_pixelshader> pixelCB{};
    ConstantBuffer<CB_Lights> lightCB{};
    ConstantBuffer<CB_Emission> emissionCB{};
    ConstantBuffer<CB_Shadow> shadowCB{};

    ConstantBuffer<CB_Tonemap> tonemapCB;

    ConstantBuffers() {
        ResetLightCounts();
    }

    void ResetLightCounts() {
        lightCB.data.pointLightCount = 0;
        lightCB.data.dirLightCount = 0;
        lightCB.data.spotLightCount = 0;
    }
};

class Graphics {
public:
    bool Initialize(HWND hWnd, int width, int height);
    void PrepareSceneObjects();
    void RenderDepthPass();
    void RenderMainPass();
    void Render();
    void ImGui();

    void Update(float deltaTime);

    ImGuiManager imguiManager;
    float shadowBias = 0.0003f;

    float exposureValue = 1.5f;
    float gammaValue = 2.2f;
    int tonemapMode = 2;

    Camera camera;
    GameObject inakaya;
    GameObject bananaCat;
    GameObject cube;
    GameObject ground;
    GameObject elysia;
    GameObject jinx;
    GameObject hutao;
    GameObject pbrSphrCube;
    GameObject repo;
    GameObject bird;
    GameObject homeRobo;

    std::vector<Light*> lights;
    SpotLight spotlight;
    DirectionalLight dirlight;
    PointLight pointlight1;
    PointLight pointlight2;
    PointLight pointlight3;

    MeshSystem meshSystem;
    ShadowMap shadowMap;
    SkyBox skyBox;

    ShaderProgram shaderhndl_mesh;
    ShaderProgram shaderhndl;
    ShaderProgram shaderhndl_nolight;
    ShaderProgram shaderhndl_shadow;
    ShaderProgram shaderhndl_shadow_mesh;

    SkyboxShaderProgram shaderhndl_sky;

private:
    bool InitializeDirectX(HWND hWnd);
    bool InitializeShaders();
    bool InitializeHDRRenderTarget();
    bool InitializeScene();
    void SetMainViewport();

    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;

    VertexShader vertexShader;
    VertexShader vertexShaderMesh;
    VertexShader vertexShader_depthOnly;
    VertexShader vertexShader_depthOnlyMesh;
    VertexShader vertexShaderSky;

    PixelShader pixelShader;
    PixelShader pixelShaderNoLight;
    PixelShader pixelShaderSky;

    VertexShader vertexShaderFullscreen;
    PixelShader pixelShaderTonemap;

    ConstantBuffers cBuffers;

    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> transparentRasterizerState;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> shadowRasterizerState;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;

    ConstantBufferSet cbSetInstanced{};
    ConstantBufferSet cbSetNonInstanced{};
    ConstantBufferSet cbSetNonInstancedLight{};

    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthWriteOffState;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;

    // HDR Rendering
    Microsoft::WRL::ComPtr<ID3D11Texture2D> hdrRenderTarget;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> hdrRenderTargetView;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> hdrShaderResourceView;

    int windowWidth = 0;
    int windowHeight = 0;

};
#endif //GRAPHICS_H