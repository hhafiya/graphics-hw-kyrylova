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

    [[nodiscard]] const DirectX::XMVECTOR &GetPositionVector() const;
    [[nodiscard]] const DirectX::XMFLOAT3 &GetPositionFloat3() const;
    [[nodiscard]] const DirectX::XMVECTOR &GetRotationVector() const;
    [[nodiscard]] const DirectX::XMFLOAT3 &GetRotationFloat3() const;

    virtual void SetPosition(const DirectX::XMVECTOR & pos);
    virtual void SetPosition(float x, float y, float z);
    virtual void AdjustPosition(const DirectX::XMVECTOR & pos);
    virtual void AdjustPosition(float x, float y, float z);
    virtual void SetRotation(const DirectX::XMVECTOR & rot);
    virtual void SetRotation(float x, float y, float z);
    virtual void AdjustRotation(const DirectX::XMVECTOR & rot);
    virtual void AdjustRotation(float x, float y, float z);
    virtual void SetLookAtPos(DirectX::XMFLOAT3 lookAtPos);

    virtual const DirectX::XMVECTOR &GetForwardVector(bool omitY);
    virtual const DirectX::XMVECTOR &GetRightVector(bool omitY);
    virtual const DirectX::XMVECTOR &GetBackwardVector(bool omitY);
    virtual const DirectX::XMVECTOR &GetLeftVector(bool omitY);

    const DirectX::XMVECTOR& GetForwardVector() { return GetForwardVector(false); }
    const DirectX::XMVECTOR& GetRightVector()   { return GetRightVector(false); }
    const DirectX::XMVECTOR& GetBackwardVector(){ return GetBackwardVector(false); }
    const DirectX::XMVECTOR& GetLeftVector()    { return GetLeftVector(false); }

protected:
    virtual void UpdateTransform() = 0;
    virtual void UpdateDirectionVectors();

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

    DirectX::XMVECTOR vec_backward{};
    DirectX::XMVECTOR vec_left{};
    DirectX::XMVECTOR vec_backward_noY{};
    DirectX::XMVECTOR vec_left_noY{};
};

#endif // TRANSFORMABLE_H
