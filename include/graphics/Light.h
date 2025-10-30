#ifndef LIGHT_H
#define LIGHT_H
#include "GameObject.h"
#include "ConstantBuffer.h"
#include "Model.h"

class Light : public GameObject {
public:
    bool Initialize(ID3D11Device * device, ID3D11DeviceContext * deviceContext,
        ConstantBuffer<CB_VS_vertexshader> & cb_vs_vertexshader,
        ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixshader,
        MeshSystem* meshSystem = nullptr,
        ShaderProgram *shaderProgram = nullptr);

    DirectX::XMFLOAT3 lightColor = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f);
    float lightStrength = 1.0f;

    float attenuation_a = 0.6f;
    float attenuation_b = 0.005f;
    float attenuation_c = 0.005f;
};
#endif //LIGHT_H
