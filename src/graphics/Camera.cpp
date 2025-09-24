#include "Camera.h"

Camera::Camera() {
    pos = XMFLOAT3(0.0f, 0.0f, 0.0f);
    posVector = XMLoadFloat3(&this->pos);
    rot = XMFLOAT3(0.0f, 0.0f, 0.0f);
    rotVector = XMLoadFloat3(&this->rot);
    UpdateViewMatrix();
}

void Camera::setProjectionValues(float fovDegrees, float aspectRatio, float nearZ, float farZ) {
    float fovRadians = (fovDegrees / 360.0f) * XM_2PI;
    projectionMatrix = XMMatrixPerspectiveFovLH(fovRadians, aspectRatio, nearZ, farZ);
}

const XMMATRIX &Camera::getViewMatrix() const {
    return viewMatrix;
}

const XMMATRIX &Camera::getProjectionMatrix() const {
    return projectionMatrix;
}

const XMVECTOR &Camera::getPositionVector() const {
    return posVector;
}

const XMFLOAT3 &Camera::getPositionFloat3() const {
    return pos;
}

const XMVECTOR &Camera::getRotationVector() const {
    return rotVector;
}

const XMFLOAT3 &Camera::getRotationFloat3() const {
    return rot;
}

void Camera::setPosition(const XMVECTOR &pos) {
    XMStoreFloat3(&this->pos, pos);
    posVector = pos;
    UpdateViewMatrix();
}

void Camera::setPosition(float x, float y, float z) {
    pos = XMFLOAT3(x, y, z);
    posVector = XMLoadFloat3(&this->pos);
    UpdateViewMatrix();
}

void Camera::adjustPosition(const XMVECTOR &pos) {
    posVector += pos;
    XMStoreFloat3(&this->pos, posVector);
    UpdateViewMatrix();
}

void Camera::adjustPosition(float x, float y, float z) {
    pos.x += x;
    pos.y += y;
    pos.z += z;
    posVector = XMLoadFloat3(&this->pos);
    UpdateViewMatrix();
}

void Camera::setRotation(const XMVECTOR &rot) {
    rotVector = rot;
    XMStoreFloat3(&this->rot, rot);
    UpdateViewMatrix();
}

void Camera::setRotation(float x, float y, float z) {
    rot = XMFLOAT3(x, y, z);
    rotVector = XMLoadFloat3(&this->rot);
    UpdateViewMatrix();
}

void Camera::adjustRotation(const XMVECTOR &rot) {
    rotVector += rot;
    XMStoreFloat3(&this->rot, rotVector);
    UpdateViewMatrix();
}

void Camera::adjustRotation(float x, float y, float z) {
    rot.x += x;
    rot.y += y;
    rot.z += z;
    rotVector = XMLoadFloat3(&this->rot);
    UpdateViewMatrix();
}

void Camera::setLookAtPos(XMFLOAT3 lookAtPos) {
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
        yaw += XM_PI;
    }
    this->setRotation(pitch, yaw, 0.0f);
}

void Camera::UpdateViewMatrix() {
    XMMATRIX camRotationMatrix = XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z);
    XMVECTOR camTarget = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, camRotationMatrix);
    camTarget += posVector;
    XMVECTOR upDir = XMVector3TransformCoord(DEFAULT_UP_VECTOR, camRotationMatrix);
    viewMatrix = XMMatrixLookAtLH(posVector, camTarget, upDir);

    XMMATRIX vecRotationMatrix = XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_backward = XMVector3TransformCoord(DEFAULT_BACKWARD_VECTOR, vecRotationMatrix);
    vec_left = XMVector3TransformCoord(DEFAULT_LEFT_VECTOR, vecRotationMatrix);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);
}

const XMVECTOR &Camera::getForwardVector() {
    return vec_forward;
}

const XMVECTOR &Camera::getRightVector() {
    return vec_right;
}

const XMVECTOR &Camera::getBackwardVector() {
    return vec_backward;
}

const XMVECTOR &Camera::getLeftVector() {
    return vec_left;
}
