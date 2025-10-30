#ifndef CONSTANTBUFFERTYPES_H
#define CONSTANTBUFFERTYPES_H

#include <DirectXMath.h>

struct CB_VS_vertexshader {
    DirectX::XMMATRIX matr;
};

struct CB_PS_pixelshader {
    float lightIntensity;
    DirectX::XMFLOAT3 lightColor;

    DirectX::XMFLOAT3 dynamycLightColor;
    float dynamycLightIntensity;
    DirectX::XMFLOAT3 dynamycLightPosition;

    float dynamicLightAttenuation_A;
    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;
};

#endif //CONSTANTBUFFERTYPES_H
