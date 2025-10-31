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

    setPosition(0.0f, 0.0f, 0.0f);
    setRotation(0.0f, 0.0f, 0.0f);
    setScale(1.0f, 1.0f, 1.0f);

    return true;
}

void Light::Apply(LightData& data) const {
    data.lightType = static_cast<int>(type);
    data.dynamicLightColor = lightColor;
    data.dynamicLightIntensity = lightStrength;

    switch (type) {
        case LightType::Point:
            data.dynamicLightPosition = getPositionFloat3();
            data.dynamicLightAttenuation_A = attenuation_a;
            data.dynamicLightAttenuation_B = attenuation_b;
            data.dynamicLightAttenuation_C = attenuation_c;
        break;
        case LightType::Directional:
            data.dynamicLightDirection = direction;
        break;
        case LightType::Spot:
            data.dynamicLightPosition = getPositionFloat3();
            data.dynamicLightSpotDirection = spotDirection;
            data.dynamicLightSpotCutoff = spotCutoff;
            data.dynamicLightAttenuation_A = attenuation_a;
            data.dynamicLightAttenuation_B = attenuation_b;
            data.dynamicLightAttenuation_C = attenuation_c;
        break;
    }
}

