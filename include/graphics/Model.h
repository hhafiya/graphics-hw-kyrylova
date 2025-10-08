#ifndef MODEL_H
#define MODEL_H

#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBuffer.h"
#include "Shaders.h"

class Model {
public:
    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *deviceContext, ID3D11ShaderResourceView * texture,
                    ConstantBuffer<CB_VS_vertexshader> &constantBuffer);

    void Draw(const DirectX::XMMATRIX &viewProjectionMatrix);

    void DrawWithLoop(const DirectX::XMMATRIX &viewProj, VertexShader& vs, PixelShader& ps1, PixelShader& ps2);

    const DirectX::XMVECTOR &getPositionVector() const;

    const DirectX::XMFLOAT3 &getPositionFloat3() const;

    const DirectX::XMVECTOR &getRotationVector() const;

    const DirectX::XMFLOAT3 &getRotationFloat3() const;

    void setPosition(const DirectX::XMVECTOR &pos);

    void setPosition(const DirectX::XMFLOAT3 &pos);

    void setPosition(float x, float y, float z);

    void adjustPosition(const DirectX::XMVECTOR &pos);

    void adjustPosition(const DirectX::XMFLOAT3 &pos);

    void adjustPosition(float x, float y, float z);

    void setRotation(const DirectX::XMVECTOR &rot);

    void setRotation(const DirectX::XMFLOAT3 &rot);

    void setRotation(float x, float y, float z);

    void adjustRotation(const DirectX::XMVECTOR &rot);

    void adjustRotation(const DirectX::XMFLOAT3 &rot);

    void adjustRotation(float x, float y, float z);

    void setLookAtPos(DirectX::XMFLOAT3 lookAtPos);

    const DirectX::XMVECTOR &getForwardVector();

    const DirectX::XMVECTOR &getRightVector();

    const DirectX::XMVECTOR &getBackwardVector();

    const DirectX::XMVECTOR &getLeftVector();

private:
    void UpdateWorldMatrix();

    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader> *constantBuffer = nullptr;
    ID3D11ShaderResourceView * texture = nullptr;

    VertexBuffer<Vertex> vertexBuffer;
    IndexBuffer indexBuffer;
    DirectX::XMMATRIX worldMatrix = DirectX::XMMatrixIdentity();

    DirectX::XMVECTOR posVector;
    DirectX::XMVECTOR rotVector;
    DirectX::XMFLOAT3 pos;
    DirectX::XMFLOAT3 rot;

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
#endif //MODEL_H
