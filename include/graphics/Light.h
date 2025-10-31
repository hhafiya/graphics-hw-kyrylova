#ifndef LIGHT_H
#define LIGHT_H
#include "GameObject.h"
#include "ConstantBuffer.h"
#include "Model.h"

enum class LightType {
    Point = 0,
    Directional = 1,
    Spot = 2
};

class Light : public GameObject {
public:
    bool Initialize(ID3D11Device * device, ID3D11DeviceContext * deviceContext,
        ConstantBuffer<CB_VS_vertexshader> & cb_vs_vertexshader,
        ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixshader,
        MeshSystem* meshSystem = nullptr,
        ShaderProgram *shaderProgram = nullptr);

    DirectX::XMFLOAT3 lightColor = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f);
    float lightStrength = 1.0f;

    float attenuation_a = 0.6f;
    float attenuation_b = 0.005f;
    float attenuation_c = 0.005f;

    DirectX::XMFLOAT3 direction = { 0.0f, -1.0f, 1.0f };

    DirectX::XMFLOAT3 spotDirection = { 0.0f, -1.0f, -1.0f };
    float spotCutoff = 0.9f;

    LightType type;
    void Apply(LightData& data) const;

    void SetColor(const DirectX::XMFLOAT3& color) { lightColor = color; }
    void SetStrength(float strength) { lightStrength = strength; }
    void SetDirection(const DirectX::XMFLOAT3& dir) {
        DirectX::XMVECTOR v = DirectX::XMLoadFloat3(&dir);
        v = DirectX::XMVector3Normalize(v);
        DirectX::XMStoreFloat3(&direction, v);
    }
    void SetSpotDirection(const DirectX::XMFLOAT3& dir) {
        DirectX::XMVECTOR v = DirectX::XMLoadFloat3(&dir);
        v = DirectX::XMVector3Normalize(v);
        DirectX::XMStoreFloat3(&spotDirection, v);
    }
    void SetSpotCutoff(float cutoff) { spotCutoff = cutoff; }
    void SetAttenuation(float a, float b, float c) {
        attenuation_a = a;
        attenuation_b = b;
        attenuation_c = c;
    }
};
#endif //LIGHT_H
