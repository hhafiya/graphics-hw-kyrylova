#include "Light.h"
#include "MeshSystem.h"

bool Light::Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext,
                        ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                        ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixshader,
                        MeshSystem* meshSystem, ShaderProgram* shaderProgram) {
    if (!GetModel().Initialize(R"(..\data\Light\light.fbx)", device, deviceContext,
                               cb_vs_vertexshader, cb_ps_pixshader))
        return false;

    if (meshSystem && shaderProgram) {
        keys = meshSystem->RegisterModel(GetModel(), shaderProgram);
    }

    SetPosition(0.0f, 0.0f, 0.0f);
    SetRotation(0.0f, 0.0f, 0.0f);
    SetScale(1.0f, 1.0f, 1.0f);

    initialized = true;

    return true;
}

void Light::Apply(PointLightData &data) const {
    data.dynamicLightColor = lightColor;
    data.dynamicLightIntensity = lightIntensity;
    data.dynamicLightPosition = GetPositionFloat3();
    data.dynamicLightAttenuation_A = attenuation_a;
    data.dynamicLightAttenuation_B = attenuation_b;
    data.dynamicLightAttenuation_C = attenuation_c;
    data.specularEnabled = specularEnabled;
}

void Light::Apply(DirectionalLightData &data) const {
    data.dynamicLightColor = lightColor;
    data.dynamicLightIntensity = lightIntensity;
    data.dynamicLightDirection = direction;
    data.specularEnabled = specularEnabled;
}

void Light::Apply(SpotLightData &data) const {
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

void Light::ApplyToBuffers(ConstantBuffer<CB_Lights>& lightCB, ConstantBuffer<CB_PS_pixelshader>& pixelCB,
                        const DirectX::XMFLOAT3& camPos) const
{
    if (!initialized) return;

    if (specularEnabled) {
        SetSpecularData(pixelCB, camPos);
    }
    switch (type) {
        case LightType::Point:
            if (lightCB.data.pointLightCount >= 8) return;
            Apply(lightCB.data.pointLights[lightCB.data.pointLightCount]);
        lightCB.data.pointLightCount++;
        break;
        case LightType::Directional:
            if (lightCB.data.dirLightCount >= 1) return;
            Apply(lightCB.data.dirLights[lightCB.data.dirLightCount]);
        lightCB.data.dirLightCount++;
        break;
        case LightType::Spot:
            if (lightCB.data.spotLightCount >= 8) return;
            Apply(lightCB.data.spotLights[lightCB.data.spotLightCount]);
        lightCB.data.spotLightCount++;
        break;
    }
}

void Light::SetColor(const DirectX::XMFLOAT3& color) {
    lightColor = color;
}

void Light::SetColor(float r, float g, float b) {
    lightColor = DirectX::XMFLOAT3(r, g, b);
}

void Light::SetIntensity(float intensity) {
    lightIntensity = intensity;
}

void Light::SetAttenuation(float a, float b, float c) {
    attenuation_a = a;
    attenuation_b = b;
    attenuation_c = c;
}

void Light::SetDirection(const DirectX::XMFLOAT3& dir) {
    DirectX::XMVECTOR v = DirectX::XMLoadFloat3(&dir);
    v = DirectX::XMVector3Normalize(v);
    DirectX::XMStoreFloat3(&direction, v);
}

void Light::SetSpotDirection(const DirectX::XMFLOAT3& dir) {
    DirectX::XMVECTOR v = DirectX::XMLoadFloat3(&dir);
    v = DirectX::XMVector3Normalize(v);
    DirectX::XMStoreFloat3(&spotDirection, v);
}

void Light::SetDirection(const DirectX::XMVECTOR& dir) {
    DirectX::XMVECTOR v = DirectX::XMVector3Normalize(dir);
    DirectX::XMStoreFloat3(&direction, v);
}

void Light::SetDirection(float x, float y, float z) {
    DirectX::XMVECTOR v = DirectX::XMVectorSet(x, y, z, 0.0f);
    v = DirectX::XMVector3Normalize(v);
    DirectX::XMStoreFloat3(&direction, v);
}

void Light::SetSpotDirection(const DirectX::XMVECTOR& dir) {
    DirectX::XMVECTOR v = DirectX::XMVector3Normalize(dir);
    DirectX::XMStoreFloat3(&spotDirection, v);
}

void Light::SetSpotCutoff(float cutoff) {
    spotCutoff = cutoff;
}

void Light::EnableSpecular() {
    specularEnabled = true;
}

void Light::SetSpecularData(ConstantBuffer<CB_PS_pixelshader>& pixelCB, const DirectX::XMFLOAT3& camPos) const {
    pixelCB.data.cameraPosition = camPos;
    pixelCB.data.specularIntensity = specularIntensity;
    pixelCB.data.specularPower = specularPower;
}

void Light::SetSpecularIntensity(float intensity) {
    specularIntensity = intensity;
}

void Light::SetSpecularPower(float power) {
    specularPower = power;
}

DirectX::XMFLOAT4X4 Light::GetLightViewProjMatrixOrtho(float orthoWidth, float orthoHeight, float nearZ, float farZ, const DirectX::XMFLOAT3& target) const {
    DirectX::XMVECTOR dir = XMLoadFloat3(&this->direction);
    dir = DirectX::XMVector3Normalize(dir);
    DirectX::XMVECTOR tgt = XMLoadFloat3(&target);
    float dist = 60.0f;
    DirectX::XMVECTOR pos = DirectX::XMVectorSubtract(tgt, DirectX::XMVectorScale(dir, dist));
    DirectX::XMVECTOR up = DirectX::XMVectorSet(0.f, 1.f, 0.f, 0.f);
    DirectX::XMMATRIX view = DirectX::XMMatrixLookAtLH(pos, tgt, up);
    DirectX::XMMATRIX proj = DirectX::XMMatrixOrthographicLH(orthoWidth, orthoHeight, nearZ, farZ);
    DirectX::XMMATRIX viewProj = XMMatrixMultiply(view, proj);
    DirectX::XMFLOAT4X4 out{};
    XMStoreFloat4x4(&out, viewProj);
    return out;
}