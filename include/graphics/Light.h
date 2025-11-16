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

constexpr int MAX_POINT_LIGHTS = 8;
constexpr int MAX_DIRECTIONAL_LIGHTS = 1;
constexpr int MAX_SPOT_LIGHTS = 8;

class Light : public GameObject {
public:
    bool initialized = false;
    DirectX::XMFLOAT3 lightColor = {1.0f, 1.0f, 1.0f};
    float lightIntensity = 1.0f;
    bool specularEnabled = false;
    float specularIntensity = 1.0f;
    float specularPower = 1.0f;

    LightType type;

    explicit Light(LightType t) : type(t) {}
    ~Light() override = default;

    virtual bool Initialize(ID3D11Device* device,
                            ID3D11DeviceContext* deviceContext,
                            ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                            ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixshader,
                            MeshSystem* meshSystem,
                            ShaderProgram* shaderProgram);

    virtual void ApplyToBuffers(ConstantBuffer<CB_Lights>& lightCB,
                                ConstantBuffer<CB_PS_pixelshader>& pixelCB,
                                const DirectX::XMFLOAT3& camPos) const {};

    [[nodiscard]] virtual DirectX::XMFLOAT4X4 GetLightViewProjMatrixOrtho(float orthoWidth,
                                                            float orthoHeight,
                                                            float nearZ,
                                                            float farZ,
                                                            const DirectX::XMFLOAT3& target) const {
        return DirectX::XMFLOAT4X4{};
    }

    [[nodiscard]] virtual DirectX::XMFLOAT3 GetDirection() const { return {0,0,0}; }
    virtual void SetDirection() const {}
    virtual void SetDirection(const DirectX::XMVECTOR& dir) {}

    virtual void SetAttenuation(float a, float b, float c) {}
    virtual void SetSpotCutoff(float cutoff) {}
    virtual void SetSpotDirection(float x, float y, float z) {}
    virtual void SetSpotDirection(const DirectX::XMVECTOR& dir) {}

    void SetColor(float r, float g, float b) { lightColor = {r, g, b}; }
    void SetIntensity(float intensity) { lightIntensity = intensity; }
    void EnableSpecular() { specularEnabled = true; }
    void SetSpecularIntensity(float intensity) { specularIntensity = intensity; }
    void SetSpecularPower(float power) { specularPower = power; }

    void SetSpecularData(ConstantBuffer<CB_PS_pixelshader>& pixelCB, const DirectX::XMFLOAT3& camPos) const {
        pixelCB.data.cameraPosition = camPos;
        pixelCB.data.specularIntensity = specularIntensity;
        pixelCB.data.specularPower = specularPower;
    }
};

class PointLight : public Light {
public:
    float attenuation_a = 0.6f;
    float attenuation_b = 0.005f;
    float attenuation_c = 0.005f;

    PointLight() : Light(LightType::Point) {}

    void SetAttenuation(float a, float b, float c) override { attenuation_a = a; attenuation_b = b; attenuation_c = c; }

    void Apply(PointLightData &data) const {
        data.dynamicLightColor = lightColor;
        data.dynamicLightIntensity = lightIntensity;
        data.dynamicLightPosition = GetPositionFloat3();
        data.dynamicLightAttenuation_A = attenuation_a;
        data.dynamicLightAttenuation_B = attenuation_b;
        data.dynamicLightAttenuation_C = attenuation_c;
        data.specularEnabled = specularEnabled;
    }

    void ApplyToBuffers(ConstantBuffer<CB_Lights>& lightCB,
                        ConstantBuffer<CB_PS_pixelshader>& pixelCB,
                        const DirectX::XMFLOAT3& camPos) const override {
        if (!initialized) return;
        if (specularEnabled) SetSpecularData(pixelCB, camPos);
        if (lightCB.data.pointLightCount >= MAX_POINT_LIGHTS) return;
        Apply(lightCB.data.pointLights[lightCB.data.pointLightCount]);
        lightCB.data.pointLightCount++;
    }
};

class DirectionalLight : public Light {
public:
    DirectX::XMFLOAT3 direction = {0.0f, -1.0f, 1.0f};

    DirectionalLight() : Light(LightType::Directional) {}

    [[nodiscard]] DirectX::XMFLOAT4X4 GetLightViewProjMatrixOrtho(float orthoWidth,
                                                            float orthoHeight,
                                                            float nearZ,
                                                            float farZ,
                                                            const DirectX::XMFLOAT3& target) const override;

    void SetDirection(float x, float y, float z) {
        DirectX::XMVECTOR v = DirectX::XMVectorSet(x, y, z, 0.0f);
        v = DirectX::XMVector3Normalize(v);
        DirectX::XMStoreFloat3(&direction, v);
    }

    void SetDirection(const DirectX::XMVECTOR& dir) override {
        DirectX::XMVECTOR v = DirectX::XMVector3Normalize(dir);
        DirectX::XMStoreFloat3(&direction, v);
    }


    [[nodiscard]] DirectX::XMFLOAT3 GetDirection()  const override { return direction; };

    void Apply(DirectionalLightData &data) const {
        data.dynamicLightColor = lightColor;
        data.dynamicLightIntensity = lightIntensity;
        data.dynamicLightDirection = direction;
        data.specularEnabled = specularEnabled;
    }

    void ApplyToBuffers(ConstantBuffer<CB_Lights>& lightCB,
                        ConstantBuffer<CB_PS_pixelshader>& pixelCB,
                        const DirectX::XMFLOAT3& camPos) const override {
        if (!initialized) return;
        if (specularEnabled) SetSpecularData(pixelCB, camPos);
        if (lightCB.data.dirLightCount >= MAX_DIRECTIONAL_LIGHTS) return;
        Apply(lightCB.data.dirLights[lightCB.data.dirLightCount]);
        lightCB.data.dirLightCount++;
    }
};

class SpotLight : public Light {
public:
    DirectX::XMFLOAT3 direction = {0.0f, -1.0f, 1.0f};
    DirectX::XMFLOAT3 spotDirection = {0.0f, -1.0f, -1.0f};
    float attenuation_a = 0.6f;
    float attenuation_b = 0.005f;
    float attenuation_c = 0.005f;
    float spotCutoff = 0.9f;

    SpotLight() : Light(LightType::Spot) {}

    void SetDirection(float x, float y, float z) {
        DirectX::XMVECTOR v = DirectX::XMVectorSet(x, y, z, 0.0f);
        v = DirectX::XMVector3Normalize(v);
        DirectX::XMStoreFloat3(&direction, v);
    }

    [[nodiscard]] DirectX::XMFLOAT3 GetDirection() const override { return direction; };

    void SetSpotDirection(float x, float y, float z) override {
        DirectX::XMVECTOR v = DirectX::XMVectorSet(x, y, z, 0.0f);
        v = DirectX::XMVector3Normalize(v);
        DirectX::XMStoreFloat3(&spotDirection, v);
    }

    void SetSpotDirection(const DirectX::XMVECTOR& dir) override {
        DirectX::XMVECTOR v = DirectX::XMVector3Normalize(dir);
        DirectX::XMStoreFloat3(&spotDirection, v);
    }

    void SetAttenuation(float a, float b, float c) override { attenuation_a = a; attenuation_b = b; attenuation_c = c; }
    void SetSpotCutoff(float cutoff) override { spotCutoff = cutoff; }

    void Apply(SpotLightData &data) const {
        data.dynamicLightColor = lightColor;
        data.dynamicLightIntensity = lightIntensity;
        data.dynamicLightPosition = GetPositionFloat3();
        data.dynamicLightDirection = spotDirection;
        data.dynamicLightSpotCutoff = spotCutoff;
        data.dynamicLightAttenuation_A = attenuation_a;
        data.dynamicLightAttenuation_B = attenuation_b;
        data.dynamicLightAttenuation_C = attenuation_c;
        data.specularEnabled = specularEnabled;
    }

    void ApplyToBuffers(ConstantBuffer<CB_Lights>& lightCB,
                        ConstantBuffer<CB_PS_pixelshader>& pixelCB,
                        const DirectX::XMFLOAT3& camPos) const override {
        if (!initialized) return;
        if (specularEnabled) SetSpecularData(pixelCB, camPos);
        if (lightCB.data.spotLightCount >= MAX_SPOT_LIGHTS) return;
        Apply(lightCB.data.spotLights[lightCB.data.spotLightCount]);
        lightCB.data.spotLightCount++;
    }
};

#endif //LIGHT_H
