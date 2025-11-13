#ifndef SHADOW_MAP_H
#define SHADOW_MAP_H
#include <wrl/client.h>
#include <d3d11.h>
#include <DirectXMath.h>

enum class ShadowMode : int {
    NoPCF_NoComparison = 0,
    PCF_NoComparison = 1,
    NoPCF_Comparison = 2,
    PCF_Comparison = 3
};

class ShadowMap {
public:
    ShadowMap() = default;
    ~ShadowMap() = default;
    bool Initialize(ID3D11Device* device, int width, int height);
    void SetRenderTarget(ID3D11DeviceContext* context);
    void SetShaderResource(ID3D11DeviceContext* context, UINT srvSlot,  ShadowMode mode);
    static void ClearShaderResource(ID3D11DeviceContext* context, UINT slot, UINT samplerSlot = 1);
    void ClearRenderTarget(ID3D11DeviceContext* context);

    [[nodiscard]] ID3D11DepthStencilView* GetDepthStencilView() const { return depthStencilView.Get(); };
    [[nodiscard]] ID3D11ShaderResourceView* GetShaderResource() const { return shaderResourceView.Get(); };

    [[nodiscard]] ID3D11SamplerState* GetComparisonSampler() const { return comparisonSampler.Get(); };
    [[nodiscard]] ID3D11SamplerState* GetRegularSampler() const { return regularSampler.Get(); };

    [[nodiscard]] int GetWidth() const { return shadowMapWidth; }
    [[nodiscard]] int GetHeight() const { return shadowMapHeight; }

    void SetLightViewProj(const DirectX::XMFLOAT4X4& matr) { lightViewProj = matr; };
    DirectX::XMFLOAT4X4 GetLightViewProj() { return lightViewProj; };

    void SetViewport(ID3D11DeviceContext* context) const;

    void SetShadowMode(ShadowMode mode) { currentShadowMode = mode; }
    [[nodiscard]] ShadowMode GetShadowMode() const { return currentShadowMode; }

private:
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shaderResourceView;

    Microsoft::WRL::ComPtr<ID3D11SamplerState> comparisonSampler;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> regularSampler;
    DirectX::XMFLOAT4X4 lightViewProj{};
    ShadowMode currentShadowMode = ShadowMode::PCF_Comparison;

    int shadowMapWidth{}, shadowMapHeight{};
};
#endif //SHADOW_MAP_H