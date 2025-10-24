#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include "Transformable.h"
#include "Model.h"
#include "MeshSystem.h"
#include <vector>

class GameObject : public Transformable {
public:
    bool Initialize(const std::string& filePath,
                    ID3D11Device* device,
                    ID3D11DeviceContext* deviceContext,
                    ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                    ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixelshader,
                    MeshSystem* meshSystem = nullptr,
                    ShaderHandler* shaderHandler = nullptr);

    void Draw(const DirectX::XMMATRIX& viewProjectionMatrix, ID3D11RasterizerState* rsState);

    const DirectX::XMVECTOR& getForwardVector();
    const DirectX::XMVECTOR& getRightVector();
    const DirectX::XMVECTOR& getBackwardVector();
    const DirectX::XMVECTOR& getLeftVector();
    const DirectX::XMVECTOR& getScaleVector() const;
    const DirectX::XMFLOAT3& getScaleFloat3() const;

    void setScale(const DirectX::XMVECTOR& m_scale);
    void setScale(float x, float y, float z);
    void setUniformScale(float s);

    void setAlpha(float a);
    float getAlpha() const;

    const DirectX::XMMATRIX& GetWorldMatrix() const { return worldMatrix; }
    Model& GetModel() { return model; }
    const std::vector<BatchResolver>& GetResolvers() const { return resolvers; }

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
    DirectX::XMFLOAT3 scale;
    DirectX::XMVECTOR scaleVector;

    float alpha = 1.0f;
    std::vector<BatchResolver> resolvers;
};

#endif // GAMEOBJECT_H