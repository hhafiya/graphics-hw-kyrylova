#ifndef TRANSFORMABLE_H
#define TRANSFORMABLE_H

#include <DirectXMath.h>

inline const DirectX::XMVECTOR DEFAULT_FORWARD_VECTOR = DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
inline const DirectX::XMVECTOR DEFAULT_UP_VECTOR = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
inline const DirectX::XMVECTOR DEFAULT_RIGHT_VECTOR = DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);

class Transformable {
public:
    virtual ~Transformable() = default;

    Transformable()
        : pos(0.0f, 0.0f, 0.0f),
          posVector(DirectX::XMLoadFloat3(&pos)),
          rot(0.0f, 0.0f, 0.0f),
          rotVector(DirectX::XMLoadFloat3(&rot))
    {}

    const DirectX::XMVECTOR &getPositionVector() const;
    const DirectX::XMFLOAT3 &getPositionFloat3() const;
    const DirectX::XMVECTOR &getRotationVector() const;
    const DirectX::XMFLOAT3 &getRotationFloat3() const;

    virtual void setPosition(const DirectX::XMVECTOR & pos);
    virtual void setPosition(float x, float y, float z);
    virtual void adjustPosition(const DirectX::XMVECTOR & pos);
    virtual void adjustPosition(float x, float y, float z);
    virtual void setRotation(const DirectX::XMVECTOR & rot);
    virtual void setRotation(float x, float y, float z);
    virtual void adjustRotation(const DirectX::XMVECTOR & rot);
    virtual void adjustRotation(float x, float y, float z);
    virtual void setLookAtPos(DirectX::XMFLOAT3 lookAtPos);

protected:
    virtual void UpdateTransform() = 0;
    virtual void UpdateDirectionVectors() = 0;

    DirectX::XMFLOAT3 pos;
    DirectX::XMVECTOR posVector;

    DirectX::XMFLOAT3 rot;
    DirectX::XMVECTOR rotVector;

    DirectX::XMVECTOR vec_forward = DEFAULT_FORWARD_VECTOR;
    DirectX::XMVECTOR vec_right = DEFAULT_RIGHT_VECTOR;
    DirectX::XMVECTOR vec_up = DEFAULT_UP_VECTOR;

    DirectX::XMVECTOR vec_forward_noY = DEFAULT_FORWARD_VECTOR;
    DirectX::XMVECTOR vec_right_noY = DEFAULT_RIGHT_VECTOR;
    DirectX::XMVECTOR vec_up_noY = DEFAULT_UP_VECTOR;

    DirectX::XMVECTOR vec_backward;
    DirectX::XMVECTOR vec_left;
    DirectX::XMVECTOR vec_backward_noY;
    DirectX::XMVECTOR vec_left_noY;
};

#endif // TRANSFORMABLE_H
