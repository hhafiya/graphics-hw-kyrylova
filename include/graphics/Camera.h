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

    const DirectX::XMVECTOR &getForwardVector(bool omitY = false);
    const DirectX::XMVECTOR &getRightVector(bool omitY = false);
    const DirectX::XMVECTOR &getBackwardVector(bool omitY = false);
    const DirectX::XMVECTOR &getLeftVector(bool omitY = false);
    void RefreshCamera() { UpdateTransform(); }

protected:
    void UpdateTransform() override;
    void UpdateDirectionVectors() override;

private:
    DirectX::XMMATRIX viewMatrix;
    DirectX::XMMATRIX projectionMatrix;
};
#endif //CAMERA_H
