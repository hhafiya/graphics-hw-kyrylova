#include "Camera.h"

Camera::Camera() {
    pos = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    posVector = XMLoadFloat3(&pos);
    rot = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    rotVector = XMLoadFloat3(&rot);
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

void Camera::UpdateTransform() {
    DirectX::XMMATRIX camRotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z);
    DirectX::XMVECTOR camTarget = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, camRotationMatrix);
    camTarget = DirectX::XMVectorAdd(camTarget, posVector);;
    DirectX::XMVECTOR upDir = XMVector3TransformCoord(DEFAULT_UP_VECTOR, camRotationMatrix);
    viewMatrix = DirectX::XMMatrixLookAtLH(posVector, camTarget, upDir);

    DirectX::XMMATRIX vecRotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_backward = DirectX::XMVectorNegate(vec_forward);
    vec_left = DirectX::XMVectorNegate(vec_right);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);
}

const DirectX::XMVECTOR &Camera::getForwardVector() {
    return vec_forward;
}

const DirectX::XMVECTOR &Camera::getRightVector() {
    return vec_right;
}

const DirectX::XMVECTOR &Camera::getBackwardVector() {
    return vec_backward;
}

const DirectX::XMVECTOR &Camera::getLeftVector() {
    return vec_left;
}
