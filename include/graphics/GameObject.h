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
                    ShaderProgram *shaderProgram = nullptr);

    [[nodiscard]] const DirectX::XMVECTOR& GetScaleVector() const;
    [[nodiscard]] const DirectX::XMFLOAT3& GetScaleFloat3() const;

    void SetScale(const DirectX::XMVECTOR& m_scale);
    void SetScale(float x, float y, float z);
    void SetUniformScale(float s);

    [[nodiscard]] const DirectX::XMMATRIX& GetWorldMatrix() const { return worldMatrix; }
    Model& GetModel() { return model; }
    const Model& GetModel() const { return model; }
    [[nodiscard]] const std::vector<ObjectKey>& GetKeys() const { return keys; }

    void UpdateAnimation(float deltaTime);
    bool HasBones() const { return model.HasBones(); }
    bool HasAnimations() const { return model.HasAnimations(); }
    bool IsAnimated() const { return model.IsAnimated(); }
    void SetAnimation(int index) { model.SetAnimation(index); }

protected:
    void UpdateTransform() override;
    std::vector<ObjectKey> keys;
private:
    Model model;
    DirectX::XMMATRIX worldMatrix = DirectX::XMMatrixIdentity();

    DirectX::XMFLOAT3 scale{};
    DirectX::XMVECTOR scaleVector{};
};

#endif // GAMEOBJECT_H