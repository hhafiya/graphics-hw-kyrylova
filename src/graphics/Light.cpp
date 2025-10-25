#include "Light.h"

bool Light::Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext,
                        ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                        ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixshader) {
    if (!GetModel().Initialize("..\\data\\Light\\light.fbx", device, deviceContext,
                               cb_vs_vertexshader, cb_ps_pixshader))
        return false;

    setPosition(0.0f, 0.0f, 0.0f);
    setRotation(0.0f, 0.0f, 0.0f);
    setScale(1.0f, 1.0f, 1.0f);

    return true;
}