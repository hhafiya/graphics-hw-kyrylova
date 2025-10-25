#include "Camera.h"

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
}

void Camera::UpdateDirectionVectors() {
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

const DirectX::XMVECTOR &Camera::getForwardVector(bool omitY) {
    if (omitY)
        return vec_forward_noY;
    return vec_forward;
}

const DirectX::XMVECTOR &Camera::getRightVector(bool omitY) {
    if (omitY)
        return vec_right_noY;
    return vec_right;
}

const DirectX::XMVECTOR &Camera::getBackwardVector(bool omitY) {
    if (omitY)
        return vec_backward_noY;
    return vec_backward;
}

const DirectX::XMVECTOR &Camera::getLeftVector(bool omitY) {
    if (omitY)
        return vec_left_noY;
    return vec_left;
}
