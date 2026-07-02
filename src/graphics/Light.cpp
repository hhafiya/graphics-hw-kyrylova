#include "Light.h"
#include "MeshSystem.h"

bool Light::Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext,
                        ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                        ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixshader,
                        MeshSystem* meshSystem, ShaderProgram* shaderProgram) {
    if (!GetModel().Initialize(R"(..\\..\\data\\Light\\light.fbx)", device, deviceContext,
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

DirectX::XMFLOAT4X4 DirectionalLight::GetLightViewProjMatrixOrtho(float orthoWidth, float orthoHeight, float nearZ, float farZ, const DirectX::XMFLOAT3& target) const {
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