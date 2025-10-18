#include "MeshSystem.h"

bool MeshSystem::Initialize(ID3D11Device* dev, ID3D11DeviceContext* cont) {
    device = dev;
    context = cont;
    return instanceBuffer.Initialize(dev, 256);
}

void MeshSystem::SetPerFrameBuffer(ConstantBuffer<CB_VS_vertexshader> *buffer) {
    sharedperFrameCB = buffer;
}

void MeshSystem::SetPerFramePixBuffer(ConstantBuffer<CB_PS_pixelshader> *buffer) {
    perFramePCB = buffer;
}

std::vector<BatchResolver> MeshSystem::RegisterModel(const Model &model, ShaderHandler *shaders) {
    std::vector<BatchResolver> res;
    const auto &meshes = model.GetMeshes();
    res.reserve(meshes.size());

    for (const auto &mesh : meshes) {
        auto bufs = std::make_unique<BufferHandler>();
        bufs->verbuf = mesh.GetVertexBuffer();
        bufs->indbuf = mesh.GetIndexBuffer();
        bufs->indexCount = mesh.GetIndexCount();

        auto mat = std::make_unique<Material>();
        mat->textures = mesh.GetTextures();

        BufferHandler *pbuffer = bufs.get();
        Material *pmat = mat.get();
        bufPool.push_back(std::move(bufs));
        materialPool.push_back(std::move(mat));
        res.push_back(BatchResolver{*shaders, pbuffer, pmat});
    }
    return res;
}

static ID3D11ShaderResourceView *FindDiffuseSRV(Material &mat) {
    for (auto &texture : mat.textures) {
        if (texture.GetType() == aiTextureType_DIFFUSE) {
            return texture.GetTextureResourceView();
        }
    }
    return nullptr;
}

BatchResolver MeshSystem::RegisterModelRaw(ID3D11Buffer* verbuf, ID3D11Buffer* indbuf, UINT indexCount,
        ID3D11ShaderResourceView* diffuseSRV, ShaderHandler *shaders) {
    auto bufs = std::make_unique<BufferHandler>();
    bufs->verbuf = verbuf;
    bufs->indbuf = indbuf;
    bufs->indexCount = indexCount;

    auto mat = std::make_unique<Material>();
    Texture texture;
    texture.SetSRV(diffuseSRV);
    mat->textures.push_back(std::move(texture));

    BufferHandler *pbuffer = bufs.get();
    Material *pmat = mat.get();
    bufPool.push_back(std::move(bufs));
    materialPool.push_back(std::move(mat));
    return BatchResolver{*shaders, pbuffer, pmat};
}

void MeshSystem::AddInstance(const BatchResolver &resolve, const DirectX::XMFLOAT4X4 &world) {
    for (auto &buck : buckets) {
        if (buck.resolver == resolve) {
            buck.instances.push_back({world});
            return;
        }
    }
    BatchBucket bucket{};
    bucket.resolver = resolve;
    bucket.instances.push_back({world});
    buckets.push_back(std::move(bucket));
}

void MeshSystem::RenderAll() {
    if (!sharedperFrameCB || !perFramePCB) {
        return;
    }
    ID3D11VertexShader* currentVS = nullptr;
    ID3D11PixelShader*  currentPS = nullptr;
    ID3D11InputLayout*  currentIL = nullptr;

    for (auto &bucket : buckets) {
        const auto instances = static_cast<UINT>(bucket.instances.size());
        if (instances == 0) { continue; }

        instanceBuffer.EnsureCapacity(device, instances);
        D3D11_MAPPED_SUBRESOURCE map{};
        context->Map(instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &map);
        memcpy(map.pData, bucket.instances.data(), sizeof(InstanceData) * instances);
        context->Unmap(instanceBuffer.Get(), 0);
        UINT strides[2] = {sizeof(Vertex), sizeof(InstanceData)};
        UINT offsets[2] = {0, 0};
        ID3D11Buffer *vbs[2] = {bucket.resolver.buffers->verbuf, instanceBuffer.Get()};
        context->IASetVertexBuffers(0, 2, vbs, strides, offsets);
        context->IASetIndexBuffer(bucket.resolver.buffers->indbuf, DXGI_FORMAT_R32_UINT, 0);

        if (bucket.resolver.shaders.vershader != currentVS) {
            context->VSSetShader(bucket.resolver.shaders.vershader, nullptr, 0);
            currentVS = bucket.resolver.shaders.vershader;
        }
        if (bucket.resolver.shaders.pixelshader != currentPS) {
            context->PSSetShader(bucket.resolver.shaders.pixelshader, nullptr, 0);
            currentPS = bucket.resolver.shaders.pixelshader;
        }
        if (bucket.resolver.shaders.inplayout != currentIL) {
            context->IASetInputLayout(bucket.resolver.shaders.inplayout);
            currentIL = bucket.resolver.shaders.inplayout;
        }

        perFramePCB->data.alpha = bucket.resolver.alpha;
        perFramePCB->ApplyChanges();
        context->PSSetConstantBuffers(0, 1, perFramePCB->GetAddressOf());

        context->VSSetConstantBuffers(0, 1, sharedperFrameCB->GetAddressOf());
        context->PSSetConstantBuffers(0, 1, perFramePCB->GetAddressOf());

        {ID3D11ShaderResourceView *srv0 = FindDiffuseSRV(*bucket.resolver.materials);
            if (srv0) {
                context->PSSetShaderResources(0, 1, &srv0);
            } else {
                ID3D11ShaderResourceView *nullSRV = nullptr;
                context->PSSetShaderResources(0, 1, &nullSRV);
            }
        }
        context->DrawIndexedInstanced(bucket.resolver.buffers->indexCount, instances, 0, 0, 0);
    }
    for (auto &bucket : buckets) {bucket.instances.clear();}
}

void MeshSystem::AddInstancesGrid(const GameObject &obj, const std::vector<BatchResolver> &resolvers,
                                      int rows, int cols,
                                      int total,
                                      float spacing) {
    int placed = 0;
    DirectX::XMMATRIX objWorld = obj.GetWorldMatrix();
    for (int i = 0; i < rows && placed < total; ++i) {
        for (int j = 0; j < cols && placed < total; ++j) {

            DirectX::XMMATRIX translation = DirectX::XMMatrixTranslation(
                i * spacing,
                0.0f,
                j * spacing
            );
            DirectX::XMMATRIX finalWorld = translation * objWorld;
            DirectX::XMFLOAT4X4 worldF;
            DirectX::XMStoreFloat4x4(&worldF, finalWorld);

            for (auto &resolver: resolvers) {
                AddInstance(resolver, worldF);
            }
            ++placed;
        }
    }
}