#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include "Transformable.h"
#include "Model.h"
#include <vector>

class MeshSystem;
class ShaderProgram;
struct ObjectKey;

class GameObject : public Transformable {
public:
    bool Initialize(const std::string& filePath,
                    ID3D11Device* device,
                    ID3D11DeviceContext* deviceContext,
                    ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                    ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixelshader,
                    MeshSystem* meshSystem = nullptr,
                    ShaderProgram *shaderProgram = nullptr);

    void Draw(const DirectX::XMMATRIX& viewProjectionMatrix, ID3D11RasterizerState* rsState);

    const DirectX::XMVECTOR& getForwardVector(bool omitY = false);
    const DirectX::XMVECTOR& getRightVector(bool omitY = false);
    const DirectX::XMVECTOR& getBackwardVector(bool omitY = false);
    const DirectX::XMVECTOR& getLeftVector(bool omitY = false);
    const DirectX::XMVECTOR& getScaleVector() const;
    const DirectX::XMFLOAT3& getScaleFloat3() const;

    void setScale(const DirectX::XMVECTOR& m_scale);
    void setScale(float x, float y, float z);
    void setUniformScale(float s);

    void setAlpha(float a);
    float getAlpha() const;

    const DirectX::XMMATRIX& GetWorldMatrix() const { return worldMatrix; }
    Model& GetModel() { return model; }
    const std::vector<ObjectKey>& GetKeys() const { return keys; }

protected:
    void UpdateTransform() override;
    std::vector<ObjectKey> keys;
private:
    Model model;
    DirectX::XMMATRIX worldMatrix = DirectX::XMMatrixIdentity();
    DirectX::XMFLOAT3 scale;

    DirectX::XMVECTOR scaleVector;
};

#endif // GAMEOBJECT_H