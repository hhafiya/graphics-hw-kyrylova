#ifndef MESHSYSTEM_H
#define MESHSYSTEM_H
#include <Camera.h>

#include "InstanceBuffer.h"
#include "Texture.h"
#include "Model.h"
#include <GameObject.h>

struct InstanceData
{
    DirectX::XMFLOAT4X4 world;
    float alpha;
};

struct ShaderHandler {
    ID3D11VertexShader* vershader = nullptr;
    ID3D11PixelShader* pixelshader = nullptr;
    ID3D11InputLayout*  inplayout = nullptr;
};

struct BufferHandler{
    ID3D11Buffer* verbuf = nullptr;
    ID3D11Buffer* indbuf = nullptr;
    UINT indexCount = 0;
};

struct Material {
    std::vector<Texture> textures;
};

struct BatchResolver {
    ShaderHandler shaders;
    BufferHandler* buffers;
    Material* materials;
    float alpha = 1.0f;

    bool operator==(const BatchResolver& o) const {
        return (shaders.vershader == o.shaders.vershader) &&
                    (shaders.pixelshader == o.shaders.pixelshader) &&
                        (shaders.inplayout == o.shaders.inplayout) &&
                            (buffers == o.buffers) &&
                                (materials == o.materials);
    }
};

struct BatchBucket {
    BatchResolver resolver;
    std::vector<InstanceData> instances;
};

class MeshSystem {
public:
    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *context);
    std::vector<BatchResolver> RegisterModel(const Model &model, ShaderHandler *shaders);
    BatchResolver RegisterModelRaw(ID3D11Buffer* verbuf, ID3D11Buffer* indbuf, UINT indexCount,
        ID3D11ShaderResourceView* diffuseSRV, ShaderHandler *shaders);
    void AddInstance(const BatchResolver& resolve, const DirectX::XMFLOAT4X4& world);
    void SetPerFrameBuffer(ConstantBuffer<CB_VS_vertexshader> *buffer);
    void SetPerFramePixBuffer(ConstantBuffer<CB_PS_pixelshader> *buffer);
    void RenderAll();

    Camera camera;

    void AddInstancesGrid(const GameObject &obj, const std::vector<BatchResolver> &resolvers,
                                      int rows, int cols,
                                      int total, float spacing);

private:
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;

    InstanceBuffer<InstanceData> instanceBuffer;

    std::vector<BatchBucket> buckets;

    std::vector<std::unique_ptr<BufferHandler>> bufPool;
    std::vector<std::unique_ptr<Material>> materialPool;

    ConstantBuffer<CB_VS_vertexshader>* sharedperFrameVCB = nullptr;
    ConstantBuffer<CB_PS_pixelshader>* sharedperFramePCB = nullptr;
};
#endif //MESHSYSTEM_H