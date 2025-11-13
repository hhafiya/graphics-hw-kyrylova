#ifndef MESHSYSTEM_H
#define MESHSYSTEM_H
#include "Camera.h"
#include "InstanceBuffer.h"
#include "Texture.h"
#include "Model.h"
#include "ShadowMap.h"

class GameObject;
class Light;

struct ConstantBufferSet {
    ConstantBuffer<CB_VS_vertexshader> *vertextConstantBuf = nullptr;
    ConstantBuffer<CB_PS_pixelshader> *pixelConstantBuf = nullptr;
    ConstantBuffer<CB_Emission> *emissionConstantBuf = nullptr;
};

struct InstanceData
{
    DirectX::XMFLOAT4X4 worldMatrix;
    ConstantBufferSet *cbSet = nullptr;
};

struct ShaderProgram {
    ID3D11VertexShader *vertexShader = nullptr;
    ID3D11PixelShader *pixelShader = nullptr;
    ID3D11InputLayout *inputLayout = nullptr;
};

struct MeshBuffers {
    ID3D11Buffer *vertexBuffer = nullptr;
    ID3D11Buffer *indexBuffer = nullptr;
    UINT indexCount = 0;
    DirectX::XMMATRIX localMatrix = DirectX::XMMatrixIdentity();
};

struct Material {
    std::vector<Texture> textures;
    float opacity = 1.0f;
};

struct ObjectKey {
    ShaderProgram* shaderProgram = nullptr;
    MeshBuffers* meshBuffers = nullptr;
    Material* materials = nullptr;

    bool operator==(const ObjectKey& b) const noexcept {
        return (shaderProgram == b.shaderProgram) &&
                    (meshBuffers == b.meshBuffers) &&
                        (materials == b.materials);
    }
};

struct Object {
    ObjectKey key;
    std::vector<InstanceData> instances;
    int emissionLightIndex = -1;
};

class MeshSystem {
public:
    MeshSystem() = default;
    ~MeshSystem();

    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *context);
    std::vector<ObjectKey> RegisterModel(const Model &model, ShaderProgram *shaders);
    void AddInstanced(const ObjectKey& key, const DirectX::XMFLOAT4X4& worldMatr, ConstantBufferSet &cbSet);
    void AddNonInstanced(const ObjectKey &key, const DirectX::XMFLOAT4X4& worldMatr, ConstantBufferSet &cbSet, int emissionLightIndex = -1);
    void AddTransparent(const ObjectKey &key, const DirectX::XMFLOAT4X4 &worldMatr, ConstantBufferSet &cbSet);

    // main render functions
    void RenderNonInstanced(bool depthOnly = false, const DirectX::XMMATRIX* lightViewProj = nullptr, ShaderProgram* overrideShader = nullptr,
         bool clearAfterRender = true);
    void RenderInstanced(bool depthOnly = false, const DirectX::XMMATRIX* lightViewProj = nullptr, ShaderProgram* overrideShader = nullptr,
         bool clearAfterRender = true);
    void RenderDepthOnly(ShadowMap& shadowMap, ShaderProgram* depthOnlyShader, ShaderProgram* depthOnlyShaderMesh);

    void CreateNonInstanced(const GameObject &obj, const std::vector<ObjectKey> &keys, ConstantBufferSet &cbSet, int emissionLightIndex = -1);
    void CreateInstancedGrid(const GameObject &obj, const std::vector<ObjectKey> &keys,
                                      int rows, int cols,
                                      int total, float spacing,
                                      ConstantBufferSet &cbSet);

    void CreateTransparent(const GameObject &obj, const std::vector<ObjectKey> &keys,
                                      ConstantBufferSet &cbSet);
    void RenderTransparent(const DirectX::XMFLOAT3& cameraPos);

    void SetLights(std::vector<Light*>* lightsVec);

    void SetStates(ID3D11DepthStencilState* depthOn, ID3D11DepthStencilState* depthOff,
                           ID3D11BlendState* blend);


    Camera camera;

private:
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;

    InstanceBuffer<InstanceData> instanceBuffer;

    std::vector<Object> instancedObjects;
    std::vector<Object> transparentObjects;
    std::vector<Object> nonInstancedObjects;

    std::vector<MeshBuffers*> buffersList;
    std::vector<Material*> materialsList;


    std::vector<Light*>* lights = nullptr;

    ID3D11DepthStencilState* depthWriteOn;
    ID3D11DepthStencilState* depthWriteOff;
    ID3D11BlendState* blendState;

    void ClearBuffers();
private:
    // helpers
    void SetShaderAndLayout(ShaderProgram* activeShader, bool depthOnly);
    ShaderProgram* GetActiveShader(bool depthOnly, ShaderProgram* overrideShader, ShaderProgram* defaultShader);
    void SetVertexConstantBuffer(ConstantBufferSet* cbSet, const DirectX::XMMATRIX& finalMatrix, bool depthOnly);
    void SetPixelResources(ConstantBufferSet* cbSet, const Object& object);
    void UpdateEmissionConstantBuffer(ConstantBufferSet* cbSet, const Object& object);
    void SetBuffers(const MeshBuffers* meshBuffers, ID3D11Buffer* additionalBuffer = nullptr);

    void EnableTransparentState();
    void DisableTransparentState();
};

inline ID3D11ShaderResourceView *FindDiffuse(Material &material) {
    for (auto &texture : material.textures) {
        if (texture.GetType() == aiTextureType_DIFFUSE) {
            return texture.GetTextureResourceView();
        }
    }
    return nullptr;
}
#endif //MESHSYSTEM_H