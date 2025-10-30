#include "MeshSystem.h"
#include "GameObject.h"
#include "ErrorLogger.h"
#include "VertexBuffer.h"

bool MeshSystem::Initialize(ID3D11Device* dev, ID3D11DeviceContext* cont) {
    device = dev;
    context = cont;
    return instanceBuffer.Initialize(dev, 256);
}

std::vector<ObjectKey> MeshSystem::RegisterModel(const Model &model, ShaderProgram *shaderProgram, bool instanced) {
    std::vector<ObjectKey> keys;
    const auto &meshes = model.GetMeshes();
    keys.reserve(meshes.size());

    for (const auto &mesh : meshes) {
        //buffer struct
        auto buffers = std::make_unique<MeshBuffers>();
        buffers->vertexBuffer = mesh.GetVertexBuffer();
        buffers->indexBuffer = mesh.GetIndexBuffer();
        buffers->indexCount = mesh.GetIndexCount();
        buffers->localMatrix = mesh.GetTransformMatrix();

        //material struct
        auto material = std::make_unique<Material>();
        material->textures = mesh.GetTextures();

        MeshBuffers *pbuffer = buffers.get();
        Material *pmaterial = material.get();
        buffersList.push_back(std::move(buffers));
        materialsList.push_back(std::move(material));
        ObjectKey key{shaderProgram, pbuffer, pmaterial};
        keys.push_back(key);
    }
    return keys;
}

void MeshSystem::AddNonInstanced(const ObjectKey &key, const DirectX::XMFLOAT4X4 &worldMatr, ConstantBufferSet &cbSet)
{
    Object obj{};
    obj.key = key;
    obj.instances.push_back({worldMatr, &cbSet});
    nonInstancedObjects.push_back(std::move(obj));
}

void MeshSystem::AddInstanced(const ObjectKey &key, const DirectX::XMFLOAT4X4 &worldMatr, ConstantBufferSet &cbSet) {
    for (auto &object : instancedObjects) {
        if (object.key == key) {
            object.instances.push_back({worldMatr, &cbSet});
            return;
        }
    }
    Object obj{};
    obj.key = key;
    obj.instances.push_back({worldMatr, &cbSet});
    instancedObjects.push_back(std::move(obj));
}

void MeshSystem::DrawNonInstanced() {
    for (auto &object : nonInstancedObjects) {
        if (!object.key.meshBuffers || !object.key.shaderProgram || object.instances.empty()) {
            ErrorLogger::Log("Non-instanced object misses buffer, shader or instances");
            continue;
        }

        context->VSSetShader(object.key.shaderProgram->vertexShader, nullptr, 0);
        context->PSSetShader(object.key.shaderProgram->pixelShader, nullptr, 0);
        context->IASetInputLayout(object.key.shaderProgram->inputLayout);

        ConstantBufferSet *cbSet = object.instances[0].cbSet;
        DirectX::XMMATRIX worldMatrix = DirectX::XMLoadFloat4x4(&object.instances[0].worldMatrix);
        DirectX::XMMATRIX finalMatrix = object.key.meshBuffers->localMatrix * worldMatrix;

        if (cbSet) {
            if (cbSet->vertextConstantBuf) {
                cbSet->vertextConstantBuf->data.matr = DirectX::XMMatrixTranspose(finalMatrix);
                cbSet->vertextConstantBuf->ApplyChanges();
                context->VSSetConstantBuffers(1, 1, cbSet->vertextConstantBuf->GetAddressOf());
            }
            if (cbSet->pixelConstantBuf) {
                context->PSSetConstantBuffers(0, 1, cbSet->pixelConstantBuf->GetAddressOf());
            }
        }

        if (object.key.materials) {
            ID3D11ShaderResourceView *srv = FindDiffuse(*object.key.materials);
            ID3D11ShaderResourceView *srvPtr = srv ? srv : nullptr;
            context->PSSetShaderResources(0, 1, &srvPtr);
        } else {
            ID3D11ShaderResourceView *nullSrv = nullptr;
            context->PSSetShaderResources(0, 1, &nullSrv);
        }

        UINT offset = 0;
        UINT stride = sizeof(Vertex);
        context->IASetVertexBuffers(0, 1, &object.key.meshBuffers->vertexBuffer, &stride, &offset);
        context->IASetIndexBuffer(object.key.meshBuffers->indexBuffer, DXGI_FORMAT_R32_UINT, 0);

        context->DrawIndexed(object.key.meshBuffers->indexCount, 0, 0);
    }
    nonInstancedObjects.clear();
}


void MeshSystem::DrawInstanced() {
    if (instancedObjects.empty()) {
        return;
    }

    for (auto &object : instancedObjects) {
        const UINT instances = static_cast<UINT>(object.instances.size());
        if (instances == 0) continue;

        if (!object.key.meshBuffers || !object.key.shaderProgram) {
            ErrorLogger::Log("Instanced object misses buffer or shader");
            continue;
        }

        context->VSSetShader(object.key.shaderProgram->vertexShader, nullptr, 0);
        context->PSSetShader(object.key.shaderProgram->pixelShader, nullptr, 0);
        context->IASetInputLayout(object.key.shaderProgram->inputLayout);

        instanceBuffer.EnsureCapacity(device, instances);

        std::vector<InstanceData> gpuInstances;
        gpuInstances.reserve(instances);
        for (auto &cpu : object.instances) {
            InstanceData id;
            DirectX::XMMATRIX local = object.key.meshBuffers->localMatrix;
            DirectX::XMMATRIX world = DirectX::XMLoadFloat4x4(&cpu.worldMatrix);
            DirectX::XMStoreFloat4x4(&id.worldMatrix, local * world);
            gpuInstances.push_back(id);
        }

        D3D11_MAPPED_SUBRESOURCE map{};
        HRESULT hr = context->Map(instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &map);
        if (FAILED(hr)) {
            ErrorLogger::Log("Failed to map instance buffer");
            continue;
        }
        memcpy(map.pData, gpuInstances.data(), sizeof(InstanceData) * gpuInstances.size());
        context->Unmap(instanceBuffer.Get(), 0);

        UINT strides[2] = { sizeof(Vertex), sizeof(InstanceData) };
        UINT offsets[2] = { 0, 0 };
        ID3D11Buffer* vbs[2] = { object.key.meshBuffers->vertexBuffer, instanceBuffer.Get() };
        context->IASetVertexBuffers(0, 2, vbs, strides, offsets);
        context->IASetIndexBuffer(object.key.meshBuffers->indexBuffer, DXGI_FORMAT_R32_UINT, 0);

        if (object.key.materials) {
            ID3D11ShaderResourceView *srv = FindDiffuse(*object.key.materials);
            ID3D11ShaderResourceView *srvPtr = srv ? srv : nullptr;
            context->PSSetShaderResources(0, 1, &srvPtr);
        } else {
            ID3D11ShaderResourceView *nullSrv = nullptr;
            context->PSSetShaderResources(0, 1, &nullSrv);
        }
        if (!object.instances.empty()) {
            ConstantBufferSet* firstCB = object.instances[0].cbSet;
            if (firstCB && firstCB->pixelConstantBuf) {
                context->PSSetConstantBuffers(0, 1, firstCB->pixelConstantBuf->GetAddressOf());
            }
        }
        context->DrawIndexedInstanced(object.key.meshBuffers->indexCount, instances, 0, 0, 0);
    }
    for (auto &bucket : instancedObjects) {
        bucket.instances.clear();
    }
}


void MeshSystem::AddInstancesGrid(const GameObject &obj, const std::vector<ObjectKey> &keys,
                                      int rows, int cols,
                                      int total,
                                      float spacing, ConstantBufferSet &cbSet) {
    int placed = 0;
    DirectX::XMMATRIX objWorld = obj.GetWorldMatrix();
    for (int i = 0; i < rows && placed < total; ++i) {
        for (int j = 0; j < cols && placed < total; ++j) {

            DirectX::XMMATRIX translation = DirectX::XMMatrixTranslation(
                i * spacing,
                0.0f,
                j * spacing
            );
            DirectX::XMMATRIX finalWorld = objWorld * translation;
            DirectX::XMFLOAT4X4 worldF;
            DirectX::XMStoreFloat4x4(&worldF, finalWorld);

            for (auto &key: keys) {
                AddInstanced(key, worldF, cbSet);
            }
            ++placed;
        }
    }
}
