#ifndef CONSTANTBUFFERTYPES_H
#define CONSTANTBUFFERTYPES_H

#include <DirectXMath.h>

struct CB_VS_vertexshader {
    DirectX::XMMATRIX matr;
};

struct CB_PS_pixelshader {
    float ambientIntensity;
    DirectX::XMFLOAT3 ambientColor;

    DirectX::XMFLOAT3 cameraPosition;
    float specularIntensity;

    float specularPower;
    DirectX::XMFLOAT3 padding1;

    float materialOpacity;
};

struct PointLightData {
    DirectX::XMFLOAT3 dynamicLightColor;
    float dynamicLightIntensity;

    DirectX::XMFLOAT3 dynamicLightPosition;
    float dynamicLightAttenuation_A;

    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;
    int specularEnabled;
    float pad;
};

struct DirectionalLightData {
    DirectX::XMFLOAT3 dynamicLightColor;
    float dynamicLightIntensity;

    DirectX::XMFLOAT3 dynamicLightDirection;
    int specularEnabled;
};

struct SpotLightData {
    DirectX::XMFLOAT3 dynamicLightColor;
    float dynamicLightIntensity;

    DirectX::XMFLOAT3 dynamicLightPosition;
    float dynamicLightAttenuation_A;

    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;
    float dynamicLightSpotCutoff;
    float padding1;

    DirectX::XMFLOAT3 dynamicLightDirection;
    int specularEnabled;
};

struct CB_Lights {
    int pointLightCount;
    int dirLightCount;
    int spotLightCount;
    float pad;

    PointLightData pointLights[8];
    DirectionalLightData dirLights[1];
    SpotLightData spotLights[8];
};

struct CB_Emission
{
    DirectX::XMFLOAT3 color;
    float intensity;
};

struct CB_Shadow
{
    DirectX::XMFLOAT4X4 lightViewProj;
    DirectX::XMFLOAT3 lightDir;
    float shadowBias;
    int shadowMode;
    float shadowMapWidth;
    float shadowMapHeight;
    float padding;
};
#endif //CONSTANTBUFFERTYPES_H
