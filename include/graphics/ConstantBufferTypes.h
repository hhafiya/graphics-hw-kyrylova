#ifndef CONSTANTBUFFERTYPES_H
#define CONSTANTBUFFERTYPES_H

#include <DirectXMath.h>
#include "Animation.h"

struct CB_VS_vertexshader {
    DirectX::XMMATRIX matr;
};

struct CB_VS_BoneBuffer {
    DirectX::XMMATRIX boneMatrices[MAX_BONES];
};

struct CB_VS_AnimationInfo {
    int hasBones;
    int hasAnimation;
    float padding[2];
};

struct CB_PS_pixelshader {
    DirectX::XMFLOAT3 cameraPosition;
    float materialOpacity;

    DirectX::XMFLOAT3 ambientColor;
    float ambientIntensity;

    DirectX::XMFLOAT3 emissionColor;
    float emissionIntensity;

    float specularIntensity;
    float specularPower;
    int usePBR;
    int hasDiffuseMap;

    int hasNormalMap;
    int hasMetallicMap;
    int hasRoughnessMap;
    int hasAoMap;

    int hasEmissionMap;
};

struct PointLightData
{
    DirectX::XMFLOAT3 dynamicLightColor;    // 12
    float dynamicLightIntensity;            // 16

    DirectX::XMFLOAT3 dynamicLightPosition; // 12
    float dynamicLightAttenuation_A;        // 16

    float dynamicLightAttenuation_B;        // 20
    float dynamicLightAttenuation_C;        // 24
    float padding1[2];
};

struct DirectionalLightData
{
    DirectX::XMFLOAT3 dynamicLightColor;    // 12
    float dynamicLightIntensity;            // 16

    DirectX::XMFLOAT3 dynamicLightDirection; // 12
    float padding1;                          // 16
};

struct SpotLightData
{
    DirectX::XMFLOAT3 dynamicLightColor;     // 12
    float dynamicLightIntensity;             // 16

    DirectX::XMFLOAT3 dynamicLightPosition;  // 12
    float dynamicLightAttenuation_A;         // 16

    float dynamicLightAttenuation_B;         // 20
    float dynamicLightAttenuation_C;         // 24
    float dynamicLightSpotCutoff;            // 28
    float padding1;                          // 32

    DirectX::XMFLOAT3 dynamicLightDirection; // 12
    float padding2;                          // 16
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

struct CB_Tonemap
{
    float exposure;
    float gamma;
    int tonemapMode;
    float padding;
};

#endif //CONSTANTBUFFERTYPES_H
