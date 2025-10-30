#include "Transformable.h"

const DirectX::XMVECTOR &Transformable::getPositionVector() const {
    return posVector;
}

const DirectX::XMFLOAT3 &Transformable::getPositionFloat3() const {
    return pos;
}

const DirectX::XMVECTOR &Transformable::getRotationVector() const {
    return rotVector;
}

const DirectX::XMFLOAT3 &Transformable::getRotationFloat3() const {
    return rot;
}

void Transformable::setPosition(const DirectX::XMVECTOR &m_pos) {
    XMStoreFloat3(&pos, m_pos);
    posVector = m_pos;
    UpdateTransform();
    UpdateDirectionVectors();
}

void Transformable::setPosition(float x, float y, float z) {
    pos = DirectX::XMFLOAT3(x, y, z);
    posVector = XMLoadFloat3(&pos);
    UpdateTransform();
    UpdateDirectionVectors();
}

void Transformable::adjustPosition(const DirectX::XMVECTOR &delta) {
    posVector = DirectX::XMVectorAdd(posVector, delta);
    XMStoreFloat3(&pos, posVector);
    UpdateTransform();
    UpdateDirectionVectors();
}

void Transformable::adjustPosition(float x, float y, float z) {
    pos.x += x;
    pos.y += y;
    pos.z += z;
    posVector = XMLoadFloat3(&pos);
    UpdateTransform();
    UpdateDirectionVectors();
}

void Transformable::setRotation(const DirectX::XMVECTOR &m_rot) {
    rotVector = m_rot;
    XMStoreFloat3(&rot, m_rot);
    UpdateTransform();
    UpdateDirectionVectors();
}

void Transformable::setRotation(float x, float y, float z) {
    rot = DirectX::XMFLOAT3(x, y, z);
    rotVector = XMLoadFloat3(&rot);
    UpdateTransform();
    UpdateDirectionVectors();
}

void Transformable::adjustRotation(const DirectX::XMVECTOR &deltaRot) {
    rotVector = DirectX::XMVectorAdd(rotVector, deltaRot);
    constexpr float kEps = 0.001f;
    constexpr float kMaxPitch = DirectX::XM_PIDIV2 - kEps;
    float pitch = DirectX::XMVectorGetX(rotVector);
    pitch = pitch > kMaxPitch ? kMaxPitch : pitch;
    pitch = pitch < -kMaxPitch ? -kMaxPitch : pitch;
    rotVector = DirectX::XMVectorSetX(rotVector, pitch);
    DirectX::XMStoreFloat3(&rot, rotVector);
    UpdateTransform();
    UpdateDirectionVectors();
}


void Transformable::adjustRotation(float x, float y, float z) {
    rot.x += x;
    rot.y += y;
    rot.z += z;

    constexpr float kEps = 0.001f;
    constexpr float kMaxPitch = DirectX::XM_PIDIV2 - kEps;

    rot.x = rot.x > kMaxPitch ? kMaxPitch : rot.x;
    rot.x = rot.x < -kMaxPitch ? -kMaxPitch : rot.x;

    rotVector = XMLoadFloat3(&rot);
    UpdateTransform();
    UpdateDirectionVectors();
}

void Transformable::setLookAtPos(DirectX::XMFLOAT3 lookAtPos) {
    if (lookAtPos.x == pos.x &&
        lookAtPos.y == pos.y &&
        lookAtPos.z == pos.z) {
        return;
    }
    lookAtPos.x = pos.x - lookAtPos.x;
    lookAtPos.y = pos.y - lookAtPos.y;
    lookAtPos.z = pos.z - lookAtPos.z;

    float pitch = 0.0f;
    if (lookAtPos.y != 0.0f) {
        const float distance = sqrt(lookAtPos.x * lookAtPos.x + lookAtPos.z * lookAtPos.z);
        pitch = atan(lookAtPos.y / distance);
    }

    float yaw = 0.0f;
    if (lookAtPos.x != 0.0f) {
        yaw = atan(lookAtPos.x / lookAtPos.z);
    }
    if (lookAtPos.z > 0) {
        yaw += DirectX::XM_PI;
    }
    setRotation(pitch, yaw, 0.0f);
}

void Transformable::UpdateDirectionVectors() {
    DirectX::XMMATRIX rotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, 0.0f);

    vec_forward = DirectX::XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, rotationMatrix);
    vec_right = DirectX::XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, rotationMatrix);
    vec_backward = DirectX::XMVectorNegate(vec_forward);
    vec_left = DirectX::XMVectorNegate(vec_right);

    DirectX::XMMATRIX rotationMatrixNoY = DirectX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);

    vec_forward_noY = DirectX::XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, rotationMatrixNoY);
    vec_right_noY   = DirectX::XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, rotationMatrixNoY);
    vec_backward_noY = DirectX::XMVectorNegate(vec_forward_noY);
    vec_left_noY     = DirectX::XMVectorNegate(vec_right_noY);

};

const DirectX::XMVECTOR &Transformable::getForwardVector(bool omitY) {
    if (omitY)
        return vec_forward_noY;
    return vec_forward;
}

const DirectX::XMVECTOR &Transformable::getRightVector(bool omitY) {
    if (omitY)
        return vec_right_noY;
    return vec_right;
}

const DirectX::XMVECTOR &Transformable::getBackwardVector(bool omitY) {
    if (omitY)
        return vec_backward_noY;
    return vec_backward;
}

const DirectX::XMVECTOR &Transformable::getLeftVector(bool omitY) {
    if (omitY)
        return vec_left_noY;
    return vec_left;
}