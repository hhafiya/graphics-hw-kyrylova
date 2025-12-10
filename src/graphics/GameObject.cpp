#include "GameObject.h"

bool GameObject::Initialize(const std::string& filePath,
                            ID3D11Device* device, ID3D11DeviceContext* deviceContext,
                            ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                            ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixelshader,
                            MeshSystem* meshSystem, ShaderProgram* shaderProgram) {
    if (!model.Initialize(filePath, device, deviceContext, cb_vs_vertexshader, cb_ps_pixelshader))
        return false;

    if (meshSystem && shaderProgram) {
        keys = meshSystem->RegisterModel(model, shaderProgram);
    }

    SetPosition(0.0f, 0.0f, 0.0f);
    SetRotation(0.0f, 0.0f, 0.0f);
    scale = {1.0f, 1.0f, 1.0f};
    scaleVector = DirectX::XMLoadFloat3(&scale);
    UpdateTransform();
    UpdateDirectionVectors();
    return true;
}

void GameObject::UpdateTransform() {
    DirectX::XMMATRIX scaleMatrix = DirectX::XMMatrixScalingFromVector(scaleVector);
    DirectX::XMMATRIX rotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z);
    DirectX::XMMATRIX translationMatrix = DirectX::XMMatrixTranslation(pos.x, pos.y, pos.z);
    worldMatrix = scaleMatrix * rotationMatrix * translationMatrix;
}

const DirectX::XMVECTOR& GameObject::GetScaleVector() const {
    return scaleVector;
}

const DirectX::XMFLOAT3& GameObject::GetScaleFloat3() const {
    return scale;
}

void GameObject::SetScale(const DirectX::XMVECTOR& m_scale) {
    scaleVector = m_scale;
    DirectX::XMStoreFloat3(&scale, m_scale);
    UpdateTransform();
}

void GameObject::SetScale(float x, float y, float z) {
    scale = { x, y, z };
    scaleVector = DirectX::XMLoadFloat3(&scale);
    UpdateTransform();
}

void GameObject::SetUniformScale(float s) {
    scale = { s, s, s };
    scaleVector = DirectX::XMLoadFloat3(&scale);
    UpdateTransform();
}

void GameObject::UpdateAnimation(float deltaTime) {
    if (model.HasBones()) {
        model.UpdateAnimation(deltaTime);
    }
}