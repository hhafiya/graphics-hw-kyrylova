#include "MeshSystem.h"
#include "ErrorLogger.h"
#include "VertexBuffer.h"
#include "GameObject.h"
#include "Light.h"

bool MeshSystem::Initialize(ID3D11Device* dev, ID3D11DeviceContext* cont) {
    device = dev;
    context = cont;
    return instanceBuffer.Initialize(dev, 256);
}

std::vector<ObjectKey> MeshSystem::RegisterModel(const Model &model, ShaderProgram *shaderProgram) {
    std::vector<ObjectKey> keys;
    const auto &meshes = model.GetMeshes();
    keys.reserve(meshes.size());

    for (const auto &mesh : meshes) {
        //buffer struct
        auto *pbuffer = new MeshBuffers();
        pbuffer->vertexBuffer = mesh.GetVertexBuffer();
        pbuffer->indexBuffer = mesh.GetIndexBuffer();
        pbuffer->indexCount = mesh.GetIndexCount();
        pbuffer->localMatrix = mesh.GetTransformMatrix();

        //material struct
        auto *pmaterial = new Material();
        pmaterial->textures = mesh.GetTextures();

        buffersList.push_back(pbuffer);
        materialsList.push_back(pmaterial);

        ObjectKey key{shaderProgram, pbuffer, pmaterial};
        keys.push_back(key);
    }
    return keys;
}

void MeshSystem::AddNonInstanced(const ObjectKey &key, const DirectX::XMFLOAT4X4 &worldMatr, ConstantBufferSet &cbSet, int emissionLightIndex)
{
    Object obj{};
    obj.key = key;
    obj.instances.push_back({worldMatr, &cbSet});
    obj.emissionLightIndex = emissionLightIndex;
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

void MeshSystem::RenderNonInstanced(bool depthOnly, const DirectX::XMMATRIX* lightViewProj, ShaderProgram* overrideShader, bool clearAfterRender) {
    for (auto &object : nonInstancedObjects) {
        if (!object.key.meshBuffers || !object.key.shaderProgram || object.instances.empty()) {
            ErrorLogger::Log("Non-instanced object misses buffer, shader or instances");
            continue;
        }

        if (depthOnly && object.emissionLightIndex >= 0) {
            continue;
        }

        ShaderProgram* activeShader = depthOnly && overrideShader
            ? overrideShader
            : object.key.shaderProgram;

        context->VSSetShader(activeShader->vertexShader, nullptr, 0);
        if (!depthOnly)
            context->PSSetShader(activeShader->pixelShader, nullptr, 0);
        context->IASetInputLayout(activeShader->inputLayout);


        ConstantBufferSet *cbSet = object.instances[0].cbSet;
        DirectX::XMMATRIX worldMatrix = DirectX::XMLoadFloat4x4(&object.instances[0].worldMatrix);
        DirectX::XMMATRIX finalMatrix = object.key.meshBuffers->localMatrix * worldMatrix;

        if (lightViewProj)
            finalMatrix *= *lightViewProj;

        if (cbSet) {
            if (cbSet->vertextConstantBuf) {
                cbSet->vertextConstantBuf->data.matr = DirectX::XMMatrixTranspose(finalMatrix);
                cbSet->vertextConstantBuf->ApplyChanges();
                if (depthOnly) {
                    context->VSSetConstantBuffers(0, 1, cbSet->vertextConstantBuf->GetAddressOf());
                } else {
                    context->VSSetConstantBuffers(1, 1, cbSet->vertextConstantBuf->GetAddressOf());
                }
            }
        }
        if (!depthOnly) {
            if (cbSet) {
                if (cbSet->pixelConstantBuf) {
                    context->PSSetConstantBuffers(0, 1, cbSet->pixelConstantBuf->GetAddressOf());
                }
                if (cbSet->emissionConstantBuf) {
                    if (object.emissionLightIndex >= 0 &&
                        lights &&
                        object.emissionLightIndex < static_cast<int>(lights->size()) &&
                        (*lights)[object.emissionLightIndex])
                    {
                        cbSet->emissionConstantBuf->data.color = (*lights)[object.emissionLightIndex]->lightColor;
                        cbSet->emissionConstantBuf->data.intensity = (*lights)[object.emissionLightIndex]->lightIntensity;
                    } else {
                        cbSet->emissionConstantBuf->data.color = {0.0f, 0.0f, 0.0f};
                        cbSet->emissionConstantBuf->data.intensity = 0.0f;
                    }

                    cbSet->emissionConstantBuf->ApplyChanges();
                    context->PSSetConstantBuffers(4, 1, cbSet->emissionConstantBuf->GetAddressOf());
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
        }

        UINT offset = 0;
        UINT stride = sizeof(Vertex);
        context->IASetVertexBuffers(0, 1, &object.key.meshBuffers->vertexBuffer, &stride, &offset);
        context->IASetIndexBuffer(object.key.meshBuffers->indexBuffer, DXGI_FORMAT_R32_UINT, 0);
        context->DrawIndexed(object.key.meshBuffers->indexCount, 0, 0);
    }
    if (clearAfterRender) {
        nonInstancedObjects.clear();
    }
}


void MeshSystem::RenderInstanced(bool depthOnly, const DirectX::XMMATRIX* lightViewProj, ShaderProgram* overrideShader, bool clearAfterRender) {
    if (instancedObjects.empty()) {
        return;
    }

    for (auto &object : instancedObjects) {
        if (!object.key.meshBuffers || !object.key.shaderProgram || object.instances.empty()) {
            ErrorLogger::Log("Instanced object misses buffer, shader or instances");
            continue;
        }

        ConstantBufferSet* firstCB = object.instances[0].cbSet;
        if (!firstCB) {
            ErrorLogger::Log("Instanced object missing constant buffer set");
            continue;
        }

        ShaderProgram* activeShader = depthOnly && overrideShader
            ? overrideShader
            : object.key.shaderProgram;

        const UINT instances = static_cast<UINT>(object.instances.size());
        if (instances == 0) continue;
        context->VSSetShader(activeShader->vertexShader, nullptr, 0);
        context->IASetInputLayout(activeShader->inputLayout);

        if (depthOnly) {
            if (lightViewProj && firstCB->vertextConstantBuf) {
                firstCB->vertextConstantBuf->data.matr = DirectX::XMMatrixTranspose(*lightViewProj);
                firstCB->vertextConstantBuf->ApplyChanges();
                context->VSSetConstantBuffers(0, 1, firstCB->vertextConstantBuf->GetAddressOf());
            }
            context->PSSetShader(nullptr, nullptr, 0);
        } else {
            context->PSSetShader(activeShader->pixelShader, nullptr, 0);
        }
        instanceBuffer.EnsureCapacity(device, instances);

        std::vector<InstanceData> gpuInstances;
        gpuInstances.reserve(instances);
        for (auto &cpu : object.instances) {
            InstanceData id;
            DirectX::XMMATRIX local = object.key.meshBuffers->localMatrix;
            DirectX::XMMATRIX world = DirectX::XMLoadFloat4x4(&cpu.worldMatrix);
            DirectX::XMMATRIX finalMatrix = local * world;

            DirectX::XMStoreFloat4x4(&id.worldMatrix, finalMatrix);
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

        if (!depthOnly) {
            if (object.key.materials) {
                ID3D11ShaderResourceView *srv = FindDiffuse(*object.key.materials);
                ID3D11ShaderResourceView *srvPtr = srv ? srv : nullptr;
                context->PSSetShaderResources(0, 1, &srvPtr);
            } else {
                ID3D11ShaderResourceView *nullSrv = nullptr;
                context->PSSetShaderResources(0, 1, &nullSrv);
            }

            if (firstCB && firstCB->pixelConstantBuf) {
                context->PSSetConstantBuffers(0, 1, firstCB->pixelConstantBuf->GetAddressOf());
            }
        }
        context->DrawIndexedInstanced(object.key.meshBuffers->indexCount, instances, 0, 0, 0);
    }

    if (clearAfterRender) {
        for (auto &obj : instancedObjects) {
            obj.instances.clear();
        }
    }
}

void MeshSystem::RenderDepthOnly(ShadowMap& shadowMap, ShaderProgram* depthOnlyShader, ShaderProgram* depthOnlyShaderMesh) {
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> oldRTV;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> oldDSV;
    context->OMGetRenderTargets(1, oldRTV.GetAddressOf(), oldDSV.GetAddressOf());

    UINT numViewports = 1;
    D3D11_VIEWPORT oldViewport{};
    context->RSGetViewports(&numViewports, &oldViewport);

    shadowMap.SetViewport(context);
    shadowMap.SetRenderTarget(context);
    shadowMap.ClearRenderTarget(context);

    DirectX::XMFLOAT4X4 mat = shadowMap.GetLightViewProj();
    DirectX::XMMATRIX lightViewProj = DirectX::XMLoadFloat4x4(&mat);

    RenderInstanced(true, &lightViewProj, depthOnlyShaderMesh, false);
    RenderNonInstanced(true, &lightViewProj, depthOnlyShader, false);

    context->OMSetRenderTargets(1, oldRTV.GetAddressOf(), oldDSV.Get());
    context->RSSetViewports(1, &oldViewport);
}

void MeshSystem::CreateNonInstanced(const GameObject &obj, const std::vector<ObjectKey> &keys,
                                      ConstantBufferSet &cbSet, int emissionLightIndex) {
    DirectX::XMMATRIX objWorld = obj.GetWorldMatrix();
    DirectX::XMFLOAT4X4 worldF{};
    DirectX::XMStoreFloat4x4(&worldF, objWorld);
    for (auto &key: keys) {
        AddNonInstanced(key, worldF, cbSet, emissionLightIndex);
    }
}

void MeshSystem::CreateInstancedGrid(const GameObject &obj, const std::vector<ObjectKey> &keys,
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
            DirectX::XMFLOAT4X4 worldF{};
            DirectX::XMStoreFloat4x4(&worldF, finalWorld);

            for (auto &key: keys) {
                AddInstanced(key, worldF, cbSet);
            }
            ++placed;
        }
    }
}

void MeshSystem::SetLights(std::vector<Light*>* lightsVec) {
    lights = lightsVec;
}

void MeshSystem::ClearBuffers() {
    for (auto p : buffersList) {
        if (p) delete p;
    }
    buffersList.clear();

    for (auto m : materialsList) {
        if (m) delete m;
    }
    materialsList.clear();
}

MeshSystem::~MeshSystem() {
    nonInstancedObjects.clear();
    instancedObjects.clear();
    ClearBuffers();
}
