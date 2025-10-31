#include "Camera.h"

void Camera::SetProjectionValues(float fovDegrees, float aspectRatio, float nearZ, float farZ) {
    float fovRadians = (fovDegrees / 360.0f) * DirectX::XM_2PI;
    projectionMatrix = DirectX::XMMatrixPerspectiveFovLH(fovRadians, aspectRatio, nearZ, farZ);
}

const DirectX::XMMATRIX &Camera::GetViewMatrix() const {
    return viewMatrix;
}

const DirectX::XMMATRIX &Camera::GetProjectionMatrix() const {
    return projectionMatrix;
}

void Camera::UpdateTransform() {
    DirectX::XMMATRIX camRotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z);
    DirectX::XMVECTOR camTarget = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, camRotationMatrix);
    camTarget = DirectX::XMVectorAdd(camTarget, posVector);;
    DirectX::XMVECTOR upDir = XMVector3TransformCoord(DEFAULT_UP_VECTOR, camRotationMatrix);
    viewMatrix = DirectX::XMMatrixLookAtLH(posVector, camTarget, upDir);
}
