#ifndef CAMERA_H
#define CAMERA_H

#include <DirectXMath.h>
#include "Transformable.h"

class Camera : public Transformable {
public:
    Camera() = default;
    void setProjectionValues(float fovDegrees, float aspectRatio, float zNear, float zFar);

    [[nodiscard]] const DirectX::XMMATRIX &getViewMatrix() const;
    [[nodiscard]] const DirectX::XMMATRIX &getProjectionMatrix() const;

    void RefreshCamera() { UpdateTransform(); }

protected:
    void UpdateTransform() override;

private:
    DirectX::XMMATRIX viewMatrix{};
    DirectX::XMMATRIX projectionMatrix{};
};
#endif //CAMERA_H
