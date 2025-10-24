#include "GameObject.h"

bool GameObject::Initialize(const std::string& filePath,
                            ID3D11Device* device, ID3D11DeviceContext* deviceContext,
                            ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                            ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixelshader,
                            MeshSystem* meshSystem, ShaderHandler* shaderHandler) {
    if (!model.Initialize(filePath, device, deviceContext, cb_vs_vertexshader, cb_ps_pixelshader))
        return false;

    if (meshSystem && shaderHandler) {
        resolvers = meshSystem->RegisterModel(model, shaderHandler);
    }

    setPosition(0.0f, 0.0f, 0.0f);
    setRotation(0.0f, 0.0f, 0.0f);
    scale = {1.0f, 1.0f, 1.0f};
    scaleVector = DirectX::XMLoadFloat3(&scale);
    UpdateTransform();
    return true;
}

void GameObject::Draw(const DirectX::XMMATRIX& viewProjectionMatrix, ID3D11RasterizerState* rsState) {
    model.Draw(worldMatrix, viewProjectionMatrix, rsState, alpha);
}

void GameObject::UpdateTransform() {
    DirectX::XMMATRIX scaleMatrix = DirectX::XMMatrixScalingFromVector(scaleVector);
    DirectX::XMMATRIX rotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z);
    DirectX::XMMATRIX translationMatrix = DirectX::XMMatrixTranslation(pos.x, pos.y, pos.z);
    worldMatrix = scaleMatrix * rotationMatrix * translationMatrix;

    DirectX::XMMATRIX horizontalRotation = DirectX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);

    vec_forward = DirectX::XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, rotationMatrix);
    vec_right = DirectX::XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, rotationMatrix);
    vec_backward = DirectX::XMVectorNegate(vec_forward);
    vec_left = DirectX::XMVectorNegate(vec_right);
}

const DirectX::XMVECTOR &GameObject::getForwardVector() {
    return vec_forward;
}

const DirectX::XMVECTOR &GameObject::getRightVector() {
    return vec_right;
}

const DirectX::XMVECTOR &GameObject::getBackwardVector() {
    return vec_backward;
}

const DirectX::XMVECTOR &GameObject::getLeftVector() {
    return vec_left;
}

const DirectX::XMVECTOR& GameObject::getScaleVector() const {
    return scaleVector;
}

const DirectX::XMFLOAT3& GameObject::getScaleFloat3() const {
    return scale;
}

void GameObject::setScale(const DirectX::XMVECTOR& m_scale) {
    scaleVector = m_scale;
    DirectX::XMStoreFloat3(&scale, m_scale);
    UpdateTransform();
}

void GameObject::setScale(float x, float y, float z) {
    scale = { x, y, z };
    scaleVector = DirectX::XMLoadFloat3(&scale);
    UpdateTransform();
}

void GameObject::setUniformScale(float s) {
    scale = { s, s, s };
    scaleVector = DirectX::XMLoadFloat3(&scale);
    UpdateTransform();
}

void GameObject::setAlpha(float a) {
    alpha = std::clamp(a, 0.0f, 1.0f);
}

float GameObject::getAlpha() const {
    return alpha;
}