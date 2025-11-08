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


    bool initialized = false;
    DirectX::XMFLOAT3 lightColor = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f);
    float lightIntensity = 1.0f;

    float attenuation_a = 0.6f;
    float attenuation_b = 0.005f;
    float attenuation_c = 0.005f;

    DirectX::XMFLOAT3 direction = { 0.0f, -1.0f, 1.0f };

    DirectX::XMFLOAT3 spotDirection = { 0.0f, -1.0f, -1.0f };
    float spotCutoff = 0.9f;

    bool specularEnabled = false;
    DirectX::XMFLOAT3 cameraPosition{};
    float specularIntensity = 1.0;
    float specularPower = 1.0;

    LightType type = LightType::Point;

    void Apply(PointLightData &data) const;
    void Apply(DirectionalLightData &data) const;
    void Apply(SpotLightData &data) const;

    void ApplyToBuffers(ConstantBuffer<CB_PointLights>& pointCB,
                        ConstantBuffer<CB_DirectionalLights>& dirCB,
                        ConstantBuffer<CB_SpotLights>& spotCB, ConstantBuffer<CB_PS_pixelshader>& pixelCB,
                        const DirectX::XMFLOAT3& camPos) const;

    void SetColor(const DirectX::XMFLOAT3& color);
    void SetColor(float r, float g, float b);
    void SetIntensity(float intensity);
    void SetAttenuation(float a, float b, float c);
    void SetDirection(const DirectX::XMFLOAT3& dir);
    void SetSpotDirection(const DirectX::XMFLOAT3& dir);
    void SetDirection(const DirectX::XMVECTOR& dir);
    void SetSpotDirection(const DirectX::XMVECTOR& dir);
    void SetSpotCutoff(float cutoff);

    void EnableSpecular();
    void SetSpecularData(ConstantBuffer<CB_PS_pixelshader>& pixelCB, const DirectX::XMFLOAT3& camPos) const;
    void SetSpecularIntensity(float intensity);
    void SetSpecularPower(float power);
    DirectX::XMFLOAT3 GetDirection() { return direction; };
    DirectX::XMFLOAT4X4 GetLightViewProjMatrixOrtho(float orthoWidth, float orthoHeight, float nearZ, float farZ, const DirectX::XMFLOAT3& target) const;

};
#endif //LIGHT_H
