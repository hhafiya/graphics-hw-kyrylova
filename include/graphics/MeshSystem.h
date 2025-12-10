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
    const Texture* diffuseMap = nullptr;
    const Texture* normalMap = nullptr;
    const Texture* metallicMap = nullptr;
    const Texture* roughnessMap = nullptr;
    const Texture* aoMap = nullptr;
    const Texture* emissiveMap = nullptr;

    int hasDiffuseMap = 0;
    int hasNormalMap = 0;
    int hasMetallicMap = 0;
    int hasRoughnessMap = 0;
    int hasAoMap = 0;
    int hasEmissionMap = 0;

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
    const GameObject* sourceObject = nullptr;
};

class MeshSystem {
public:
    MeshSystem() = default;
    ~MeshSystem();

    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *context);
    std::vector<ObjectKey> RegisterModel(const Model &model, ShaderProgram *shaders);
    void AddInstanced(const ObjectKey& key, const DirectX::XMFLOAT4X4& worldMatr, ConstantBufferSet &cbSet);
    void AddNonInstanced(const ObjectKey &key, const DirectX::XMFLOAT4X4& worldMatr, ConstantBufferSet &cbSet, const GameObject* srcObj, int emissionLightIndex = -1);
    void AddTransparent(const ObjectKey &key, const DirectX::XMFLOAT4X4 &worldMatr, ConstantBufferSet &cbSet, const GameObject* srcObj);

    void RenderNonInstanced(bool depthOnly = false, const DirectX::XMMATRIX* lightViewProj = nullptr, ShaderProgram* overrideShader = nullptr,
         bool clearAfterRender = true);
    void RenderTransparent();
    void RenderInstanced(bool depthOnly = false, const DirectX::XMMATRIX* lightViewProj = nullptr, ShaderProgram* overrideShader = nullptr,
         bool clearAfterRender = true);
    void RenderDepthOnly(ShadowMap& shadowMap, ShaderProgram* depthOnlyShader, ShaderProgram* depthOnlyShaderMesh);

    void CreateNonInstanced(const GameObject& obj, const std::vector<ObjectKey>& keys,
                           ConstantBufferSet& cbSet, int emissionLightIndex = -1);
    void CreateInstancedGrid(const GameObject &obj, const std::vector<ObjectKey> &keys,
                                      int rows, int cols,
                                      int total, float spacing,
                                      ConstantBufferSet &cbSet);

    void SetStates(ID3D11DepthStencilState* depthOn, ID3D11DepthStencilState* depthOff, ID3D11BlendState* blend);
    void SetLights(std::vector<Light*>* lightsVec);

    void SetPBRMode(bool enablePBR) { usePBR = enablePBR; }
    bool GetPBRMode() const { return usePBR; }


    Camera camera;
    bool usePBR = true;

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

    // helpers
    void SetShaderAndLayout(ShaderProgram* activeShader, bool depthOnly);
    ShaderProgram* GetActiveShader(bool depthOnly, ShaderProgram* overrideShader, ShaderProgram* defaultShader);
    void SetVertexConstantBuffer(ConstantBufferSet* cbSet, const DirectX::XMMATRIX& finalMatrix, bool depthOnly);
    void SetPixelResources(ConstantBufferSet* cbSet, const Object& object);
    void UpdateEmissionConstantBuffer(ConstantBufferSet* cbSet, const Object& object);
    void SetBuffers(const MeshBuffers* meshBuffers, ID3D11Buffer* additionalBuffer = nullptr);
    static void SortTransparentObjects(std::vector<Object>& objects, const DirectX::XMFLOAT3& cameraPos);
    bool InitializeBoneBuffers(ID3D11Device* device, ID3D11DeviceContext* deviceContext);
    void SetBoneConstantBuffers(const GameObject* sourceObj);

    void EnableTransparentState();
    void DisableTransparentState();

    ConstantBuffer<CB_VS_BoneBuffer> boneBuffer;
    ConstantBuffer<CB_VS_AnimationInfo> animInfoBuffer;
    bool boneBuffersInitialized = false;
};
#endif //MESHSYSTEM_H