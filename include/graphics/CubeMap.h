#ifndef CUBEMAP_H
#define CUBEMAP_H
#include <d3d11.h>
#include <DirectXMath.h>
#include <vector>
#include <string>
#include <wrl/client.h>
#include "ConstantBuffer.h"

struct SkyboxShaderProgram
{
    ID3D11VertexShader *vertexShader = nullptr;
    ID3D11PixelShader *pixelShader = nullptr;
    ID3D11InputLayout *inputLayout = nullptr;
};

class CubeMap {
public:
    bool Initialize(ID3D11Device* device, ID3D11DeviceContext* context, const SkyboxShaderProgram& shaderHandle);
    void Render(ID3D11DeviceContext* context, DirectX::XMMATRIX& view, DirectX::XMMATRIX& proj);

private:
    bool LoadCubeTextures(ID3D11Device* device, const std::vector<std::wstring>& files);
    bool CreateCubeGeometry(ID3D11Device* device);
    bool CreateStates(ID3D11Device* device);

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> cubeSRV;
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthDisableState;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerNoCull;

    ConstantBuffer<CB_VS_vertexshader> cb_vs_sky{};

    std::vector<std::wstring> skyboxFiles = {
        L"..\\\\data\\\\CubeMap\\\\px.png", // +X (right)
        L"..\\\\data\\\\CubeMap\\\\nx.png", // -X (left)
        L"..\\\\data\\\\CubeMap\\\\py.png", // +Y (top)
        L"..\\\\data\\\\CubeMap\\\\ny.png", // -Y (bottom)
        L"..\\\\data\\\\CubeMap\\\\pz.png", // +Z (front)
        L"..\\\\data\\\\CubeMap\\\\nz.png"  // -Z (back)
    };

    UINT indexCount = 0;
    SkyboxShaderProgram shaderProgram;

    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
};


#endif //CUBEMAP_H