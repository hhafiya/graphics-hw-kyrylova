#ifndef CAMERA_H
#define CAMERA_H

#include <DirectXMath.h>

class Camera {
public:
    Camera();
    void setProjectionValues(float fovDegrees, float aspectRatio, float zNear, float zFar);

    const DirectX::XMMATRIX &getViewMatrix() const;
    const DirectX::XMMATRIX &getProjectionMatrix() const;

    const DirectX::XMVECTOR &getPositionVector() const;
    const DirectX::XMFLOAT3 &getPositionFloat3() const;
    const DirectX::XMVECTOR &getRotationVector() const;
    const DirectX::XMFLOAT3 &getRotationFloat3() const;

    void setPosition(const DirectX::XMVECTOR & pos);
    void setPosition(float x, float y, float z);
    void adjustPosition(const DirectX::XMVECTOR & pos);
    void adjustPosition(float x, float y, float z);
    void setRotation(const DirectX::XMVECTOR & rot);
    void setRotation(float x, float y, float z);
    void adjustRotation(const DirectX::XMVECTOR & rot);
    void adjustRotation(float x, float y, float z);
    void setLookAtPos(DirectX::XMFLOAT3 lookAtPos);
    const DirectX::XMVECTOR &getForwardVector();
    const DirectX::XMVECTOR &getRightVector();
    const DirectX::XMVECTOR &getBackwardVector();
    const DirectX::XMVECTOR &getLeftVector();

private:
    void UpdateViewMatrix();
    DirectX::XMVECTOR posVector;
    DirectX::XMVECTOR rotVector;
    DirectX::XMFLOAT3 pos;
    DirectX::XMFLOAT3 rot;
    DirectX::XMMATRIX viewMatrix;
    DirectX::XMMATRIX projectionMatrix;

    const DirectX::XMVECTOR DEFAULT_FORWARD_VECTOR = DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
    const DirectX::XMVECTOR DEFAULT_UP_VECTOR = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
    const DirectX::XMVECTOR DEFAULT_BACKWARD_VECTOR = DirectX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f);
    const DirectX::XMVECTOR DEFAULT_LEFT_VECTOR = DirectX::XMVectorSet(-1.0f, 0.0f, 0.0f, 0.0f);
    const DirectX::XMVECTOR DEFAULT_RIGHT_VECTOR = DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);

    DirectX::XMVECTOR vec_forward;
    DirectX::XMVECTOR vec_left;
    DirectX::XMVECTOR vec_right;
    DirectX::XMVECTOR vec_backward;

};
#endif //CAMERA_H
