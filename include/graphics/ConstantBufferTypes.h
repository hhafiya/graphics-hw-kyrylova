#ifndef CONSTANTBUFFERTYPES_H
#define CONSTANTBUFFERTYPES_H

#include <DirectXMath.h>

struct CB_VS_vertexshader {
    DirectX::XMMATRIX matr;
};

struct LightData {
    DirectX::XMFLOAT3 dynamicLightColor;
    float dynamicLightIntensity;

    DirectX::XMFLOAT3 dynamicLightPosition;
    float dynamicLightAttenuation_A;

    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;
    float padding1[2];

    DirectX::XMFLOAT3 dynamicLightDirection;
    float padding2;

    DirectX::XMFLOAT3 dynamicLightSpotDirection;
    float dynamicLightSpotCutoff;

    int lightType;
    float padding3[3];
};


struct CB_PS_pixelshader {
    float ambientIntensity;
    DirectX::XMFLOAT3 ambientColor;

    int lightCount;
    float padding[3];
    LightData lights[8];
};

#endif //CONSTANTBUFFERTYPES_H
