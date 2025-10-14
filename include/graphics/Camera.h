#ifndef CAMERA_H
#define CAMERA_H

#include <DirectXMath.h>
#include "Transformable.h"

class Camera : public Transformable {
public:
    Camera() = default;
    void setProjectionValues(float fovDegrees, float aspectRatio, float zNear, float zFar);

    const DirectX::XMMATRIX &getViewMatrix() const;
    const DirectX::XMMATRIX &getProjectionMatrix() const;

    const DirectX::XMVECTOR &getForwardVector();
    const DirectX::XMVECTOR &getRightVector();
    const DirectX::XMVECTOR &getBackwardVector();
    const DirectX::XMVECTOR &getLeftVector();
    void RefreshCamera() { UpdateTransform(); }

protected:
    void UpdateTransform() override;

private:
    DirectX::XMMATRIX viewMatrix;
    DirectX::XMMATRIX projectionMatrix;

    DirectX::XMVECTOR vec_forward = DEFAULT_FORWARD_VECTOR;
    DirectX::XMVECTOR vec_right = DEFAULT_RIGHT_VECTOR;
    DirectX::XMVECTOR vec_up = DEFAULT_UP_VECTOR;
    DirectX::XMVECTOR vec_backward;
    DirectX::XMVECTOR vec_left;
};
#endif //CAMERA_H
