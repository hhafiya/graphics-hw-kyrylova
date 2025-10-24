#ifndef CONSTANTBUFFERTYPES_H
#define CONSTANTBUFFERTYPES_H

#include <DirectXMath.h>

struct CB_VS_vertexshader {
    DirectX::XMMATRIX matr;
};

struct CB_PS_pixelshader {
    float alpha = 1.0f;
    DirectX::XMFLOAT3 lightColor;
    float ambientIntensity;
    float padding[3];
};

#endif //CONSTANTBUFFERTYPES_H
