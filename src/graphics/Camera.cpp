#include "Camera.h"

Camera::Camera() {
    pos = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    posVector = XMLoadFloat3(&pos);
    rot = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::setProjectionValues(float fovDegrees, float aspectRatio, float nearZ, float farZ) {
    float fovRadians = (fovDegrees / 360.0f) * DirectX::XM_2PI;
    projectionMatrix = DirectX::XMMatrixPerspectiveFovLH(fovRadians, aspectRatio, nearZ, farZ);
}

const DirectX::XMMATRIX &Camera::getViewMatrix() const {
    return viewMatrix;
}

const DirectX::XMMATRIX &Camera::getProjectionMatrix() const {
    return projectionMatrix;
}

const DirectX::XMVECTOR &Camera::getPositionVector() const {
    return posVector;
}

const DirectX::XMFLOAT3 &Camera::getPositionFloat3() const {
    return pos;
}

const DirectX::XMVECTOR &Camera::getRotationVector() const {
    return rotVector;
}

const DirectX::XMFLOAT3 &Camera::getRotationFloat3() const {
    return rot;
}

void Camera::setPosition(const DirectX::XMVECTOR &pos) {
    XMStoreFloat3(&this->pos, pos);
    posVector = pos;
    UpdateViewMatrix();
}

void Camera::setPosition(float x, float y, float z) {
    pos = DirectX::XMFLOAT3(x, y, z);
    posVector = XMLoadFloat3(&pos);
    UpdateViewMatrix();
}

void Camera::adjustPosition(const DirectX::XMVECTOR &pos) {
    posVector = DirectX::XMVectorAdd(posVector, pos);
    XMStoreFloat3(&this->pos, posVector);
    UpdateViewMatrix();
}

void Camera::adjustPosition(float x, float y, float z) {
    pos.x += x;
    pos.y += y;
    pos.z += z;
    posVector = XMLoadFloat3(&pos);
    UpdateViewMatrix();
}

void Camera::setRotation(const DirectX::XMVECTOR &rot) {
    rotVector = rot;
    XMStoreFloat3(&this->rot, rot);
    UpdateViewMatrix();
}

void Camera::setRotation(float x, float y, float z) {
    rot = DirectX::XMFLOAT3(x, y, z);
    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::adjustRotation(const DirectX::XMVECTOR &rot) {
    rotVector = DirectX::XMVectorAdd(rotVector, rot);

    constexpr float kEps = 0.001f;
    constexpr float kMaxPitch = DirectX::XM_PIDIV2 - kEps;

    float pitch = DirectX::XMVectorGetX(rotVector);
    pitch = pitch > kMaxPitch ? kMaxPitch : pitch;
    pitch = pitch < -kMaxPitch ? -kMaxPitch : pitch;

    rotVector = DirectX::XMVectorSetX(rotVector, pitch);

    DirectX::XMStoreFloat3(&this->rot, rotVector);
    UpdateViewMatrix();
}

void Camera::adjustRotation(float x, float y, float z) {
    rot.x += x;
    rot.y += y;
    rot.z += z;

    constexpr float kEps = 0.001f;
    constexpr float kMaxPitch = DirectX::XM_PIDIV2 - kEps;

    rot.x = rot.x > kMaxPitch ? kMaxPitch : rot.x;
    rot.x = rot.x < -kMaxPitch ? -kMaxPitch : rot.x;

    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::setLookAtPos(DirectX::XMFLOAT3 lookAtPos) {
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

void Camera::UpdateViewMatrix() {
    DirectX::XMMATRIX camRotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z);
    DirectX::XMVECTOR camTarget = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, camRotationMatrix);
    camTarget = DirectX::XMVectorAdd(camTarget, posVector);;
    DirectX::XMVECTOR upDir = XMVector3TransformCoord(DEFAULT_UP_VECTOR, camRotationMatrix);
    viewMatrix = DirectX::XMMatrixLookAtLH(posVector, camTarget, upDir);

    DirectX::XMMATRIX vecRotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_backward = XMVector3TransformCoord(DEFAULT_BACKWARD_VECTOR, vecRotationMatrix);
    vec_left = XMVector3TransformCoord(DEFAULT_LEFT_VECTOR, vecRotationMatrix);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);
}

const DirectX::XMVECTOR &Camera::getForwardVector() {
    return vec_forward;
}

const DirectX::XMVECTOR &Camera::getRightVector() {
    return vec_right;
}

const DirectX:: XMVECTOR &Camera::getBackwardVector() {
    return vec_backward;
}

const DirectX::XMVECTOR &Camera::getLeftVector() {
    return vec_left;
}
