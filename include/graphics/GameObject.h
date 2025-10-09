#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include "Transformable.h"
#include "Model.h"

class GameObject : public Transformable {
public:
    bool Initialize(const std::string& filePath,
                    ID3D11Device* device,
                    ID3D11DeviceContext* deviceContext,
                    ID3D11ShaderResourceView* texture,
                    ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                    ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixelshader);

    void Draw(const DirectX::XMMATRIX& viewProjectionMatrix, ID3D11RasterizerState* rsState);

    const DirectX::XMVECTOR& getForwardVector();
    const DirectX::XMVECTOR& getRightVector();
    const DirectX::XMVECTOR& getBackwardVector();
    const DirectX::XMVECTOR& getLeftVector();

protected:
    void UpdateTransform() override;

private:
    Model model;
    DirectX::XMMATRIX worldMatrix = DirectX::XMMatrixIdentity();

    DirectX::XMVECTOR vec_forward = DEFAULT_FORWARD_VECTOR;
    DirectX::XMVECTOR vec_right = DEFAULT_RIGHT_VECTOR;
    DirectX::XMVECTOR vec_up = DEFAULT_UP_VECTOR;
    DirectX::XMVECTOR vec_backward;
    DirectX::XMVECTOR vec_left;
};

#endif // GAMEOBJECT_H
