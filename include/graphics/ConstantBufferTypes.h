#ifndef CONSTANTBUFFERTYPES_H
#define CONSTANTBUFFERTYPES_H

#include <DirectXMath.h>

struct CB_VS_vertexshader {
    DirectX::XMMATRIX matr;
};

struct CB_PS_pixelshader {
    float alpha;                // 4 bytes
    float lightIntensity;       // 4 bytes
    float padding[2];           // 8 bytes to fill 16 bytes

    DirectX::XMFLOAT3 lightColor; // 12 bytes
    float padding2; //4

    DirectX::XMFLOAT3 dynamycLightColor; //12
    float dynamycLightIntensity; //4

    DirectX::XMFLOAT3 dynamycLightPosition; //12
    float padding3; //4

    float dynamicLightAttenuation_A; //4
    float dynamicLightAttenuation_B; //4
    float dynamicLightAttenuation_C; //4
    float padding4; //4
};

#endif //CONSTANTBUFFERTYPES_H
