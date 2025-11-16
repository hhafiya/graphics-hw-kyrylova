#include "MeshSystem.h"
#include "ErrorLogger.h"
#include "VertexBuffer.h"
#include "GameObject.h"
#include "Light.h"

bool MeshSystem::Initialize(ID3D11Device *dev, ID3D11DeviceContext *cont) {
    device = dev;
    context = cont;
    return instanceBuffer.Initialize(dev, 256);
}

std::vector<ObjectKey> MeshSystem::RegisterModel(const Model &model, ShaderProgram *shaderProgram) {
    std::vector<ObjectKey> keys;
    const auto &meshes = model.GetMeshes();
    keys.reserve(meshes.size());

    for (const auto &mesh: meshes) {
        //buffer struct
        auto *pbuffer = new MeshBuffers();
        pbuffer->vertexBuffer = mesh.GetVertexBuffer();
        pbuffer->indexBuffer = mesh.GetIndexBuffer();
        pbuffer->indexCount = mesh.GetIndexCount();
        pbuffer->localMatrix = mesh.GetTransformMatrix();

        //material struct
        auto *pmaterial = new Material();
        pmaterial->textures = mesh.GetTextures();
        pmaterial->opacity = mesh.GetOpacity();

        buffersList.push_back(pbuffer);
        materialsList.push_back(pmaterial);

        ObjectKey key{shaderProgram, pbuffer, pmaterial};
        keys.push_back(key);
    }
    return keys;
}

void MeshSystem::AddNonInstanced(const ObjectKey &key, const DirectX::XMFLOAT4X4 &worldMatr, ConstantBufferSet &cbSet,
                                 int emissionLightIndex) {
    Object obj{};
    obj.key = key;
    obj.instances.push_back({worldMatr, &cbSet});
    obj.emissionLightIndex = emissionLightIndex;
    nonInstancedObjects.push_back(std::move(obj));
}

void MeshSystem::AddInstanced(const ObjectKey &key, const DirectX::XMFLOAT4X4 &worldMatr, ConstantBufferSet &cbSet) {
    for (auto &object: instancedObjects) {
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

void MeshSystem::AddTransparent(const ObjectKey &key, const DirectX::XMFLOAT4X4 &worldMatr, ConstantBufferSet &cbSet) {
    Object obj{};
    obj.key = key;
    obj.instances.push_back({worldMatr, &cbSet});
    transparentObjects.push_back(std::move(obj));
}

// main render
void MeshSystem::RenderNonInstanced(bool depthOnly, const DirectX::XMMATRIX *lightViewProj,
                                    ShaderProgram *overrideShader, bool clearAfterRender) {
    if (nonInstancedObjects.empty())
        return;
    ShaderProgram *lastShader = nullptr;
    for (auto &object: nonInstancedObjects) {
        if (!object.key.meshBuffers || !object.key.shaderProgram || object.instances.empty()) {
            ErrorLogger::Log("Non-instanced object misses buffer, shader or instances");
            continue;
        }
        if (depthOnly && object.emissionLightIndex >= 0) {
            continue;
        }
        ShaderProgram *activeShader = GetActiveShader(depthOnly, overrideShader, object.key.shaderProgram);
        if (activeShader != lastShader) {
            SetShaderAndLayout(activeShader, depthOnly);
            lastShader = activeShader;
        }

        ConstantBufferSet *cbSet = object.instances[0].cbSet;
        DirectX::XMMATRIX worldMatrix = DirectX::XMLoadFloat4x4(&object.instances[0].worldMatrix);
        DirectX::XMMATRIX finalMatrix = object.key.meshBuffers->localMatrix * worldMatrix;

        if (depthOnly && lightViewProj)
            finalMatrix *= *lightViewProj;

        SetVertexConstantBuffer(cbSet, finalMatrix, depthOnly);

        if (!depthOnly) {
            SetPixelResources(cbSet, object);
        }
        SetBuffers(object.key.meshBuffers);
        context->DrawIndexed(object.key.meshBuffers->indexCount, 0, 0);
    }
    if (clearAfterRender) {
        nonInstancedObjects.clear();
    }
}

void MeshSystem::RenderTransparent() {
    if (transparentObjects.empty())
        return;
    ShaderProgram *lastShader = nullptr;
    DirectX::XMFLOAT3 cameraPos = camera.GetPositionFloat3();
    SortTransparentObjects(transparentObjects, cameraPos);
    EnableTransparentState();

    for (auto &object: transparentObjects) {
        if (!object.key.meshBuffers || !object.key.shaderProgram || object.instances.empty())
            continue;

        ShaderProgram *activeShader = object.key.shaderProgram;
        if (activeShader != lastShader) {
            SetShaderAndLayout(activeShader, false);
            lastShader = activeShader;
        }

        ConstantBufferSet *cbSet = object.instances[0].cbSet;
        DirectX::XMMATRIX world = DirectX::XMLoadFloat4x4(&object.instances[0].worldMatrix);
        DirectX::XMMATRIX finalMatrix = object.key.meshBuffers->localMatrix * world;

        SetVertexConstantBuffer(cbSet, finalMatrix, false);
        SetPixelResources(cbSet, object);

        SetBuffers(object.key.meshBuffers);
        context->DrawIndexed(object.key.meshBuffers->indexCount, 0, 0);
    }

    DisableTransparentState();
    transparentObjects.clear();
}


void MeshSystem::RenderInstanced(bool depthOnly, const DirectX::XMMATRIX *lightViewProj, ShaderProgram *overrideShader,
                                 bool clearAfterRender) {
    if (instancedObjects.empty()) {
        return;
    }
    ShaderProgram *lastShader = nullptr;
    for (auto &object: instancedObjects) {
        if (!object.key.meshBuffers || !object.key.shaderProgram || object.instances.empty()) {
            ErrorLogger::Log("Instanced object misses buffer, shader or instances");
            continue;
        }

        ConstantBufferSet *firstCB = object.instances[0].cbSet;
        if (!firstCB) {
            ErrorLogger::Log("Instanced object missing constant buffer set");
            continue;
        }
        ShaderProgram *activeShader = GetActiveShader(depthOnly, overrideShader, object.key.shaderProgram);
        if (activeShader != lastShader) {
            SetShaderAndLayout(activeShader, depthOnly);
            lastShader = activeShader;
        }

        const UINT instances = static_cast<UINT>(object.instances.size());
        if (instances == 0) continue;

        if (depthOnly && lightViewProj) {
            SetVertexConstantBuffer(firstCB, *lightViewProj, depthOnly);
        }
        instanceBuffer.EnsureCapacity(device, instances);

        std::vector<InstanceData> gpuInstances;
        gpuInstances.reserve(instances);
        for (auto &cpu: object.instances) {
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

        SetBuffers(object.key.meshBuffers, instanceBuffer.Get());

        if (!depthOnly) {
            SetPixelResources(firstCB, object);
        }
        context->DrawIndexedInstanced(object.key.meshBuffers->indexCount, instances, 0, 0, 0);
    }
    if (clearAfterRender) {
        for (auto &obj: instancedObjects) {
            obj.instances.clear();
        }
    }
}

void MeshSystem::RenderDepthOnly(ShadowMap &shadowMap, ShaderProgram *depthOnlyShader,
                                 ShaderProgram *depthOnlyShaderMesh) {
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

    RenderNonInstanced(true, &lightViewProj, depthOnlyShader, false);
    RenderInstanced(true, &lightViewProj, depthOnlyShaderMesh, false);

    context->OMSetRenderTargets(1, oldRTV.GetAddressOf(), oldDSV.Get());
    context->RSSetViewports(1, &oldViewport);
}

void MeshSystem::CreateNonInstanced(const GameObject &obj, const std::vector<ObjectKey> &keys,
                                    ConstantBufferSet &cbSet, int emissionLightIndex) {
    DirectX::XMMATRIX objWorld = obj.GetWorldMatrix();
    DirectX::XMFLOAT4X4 worldF{};
    DirectX::XMStoreFloat4x4(&worldF, objWorld);
    for (auto &key: keys) {
        if (key.materials && key.materials->opacity < 1.0f) {
            AddTransparent(key, worldF, cbSet);
        } else {
            AddNonInstanced(key, worldF, cbSet, emissionLightIndex);
        }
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
                static_cast<float>(i) * spacing,
                0.0f,
                static_cast<float>(j) * spacing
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

void MeshSystem::SetStates(ID3D11DepthStencilState *depthOn, ID3D11DepthStencilState *depthOff,
                           ID3D11BlendState *blend) {
    depthWriteOn = depthOn;
    depthWriteOff = depthOff;
    blendState = blend;
}

void MeshSystem::EnableTransparentState() {
    float blendFactor[4] = {0, 0, 0, 0};

    // Depth test ON, depth write OFF
    context->OMSetDepthStencilState(depthWriteOff, 1);
    context->OMSetBlendState(blendState, blendFactor, 0xffffffff);
}

void MeshSystem::DisableTransparentState() {
    float blendFactor[4] = {0, 0, 0, 0};

    // Depth write ON
    context->OMSetDepthStencilState(depthWriteOn, 1);
    // Blending OFF
    context->OMSetBlendState(nullptr, blendFactor, 0xffffffff);
}


// helpers
void MeshSystem::SetShaderAndLayout(ShaderProgram *activeShader, bool depthOnly) {
    context->VSSetShader(activeShader->vertexShader, nullptr, 0);
    if (!depthOnly)
        context->PSSetShader(activeShader->pixelShader, nullptr, 0);
    context->IASetInputLayout(activeShader->inputLayout);
}

ShaderProgram *MeshSystem::GetActiveShader(bool depthOnly, ShaderProgram *overrideShader,
                                           ShaderProgram *defaultShader) {
    return depthOnly && overrideShader ? overrideShader : defaultShader;
}

void MeshSystem::SetVertexConstantBuffer(ConstantBufferSet *cbSet, const DirectX::XMMATRIX &finalMatrix,
                                         bool depthOnly) {
    if (cbSet && cbSet->vertextConstantBuf) {
        cbSet->vertextConstantBuf->data.matr = DirectX::XMMatrixTranspose(finalMatrix);
        cbSet->vertextConstantBuf->ApplyChanges();
        if (depthOnly) {
            context->VSSetConstantBuffers(0, 1, cbSet->vertextConstantBuf->GetAddressOf());
        } else {
            context->VSSetConstantBuffers(1, 1, cbSet->vertextConstantBuf->GetAddressOf());
        }
    }
}

void MeshSystem::SetPixelResources(ConstantBufferSet *cbSet, const Object &object) {
    if (cbSet) {
        if (cbSet->pixelConstantBuf) {
            if (object.key.materials) {
                cbSet->pixelConstantBuf->data.materialOpacity = object.key.materials->opacity;
            } else {
                cbSet->pixelConstantBuf->data.materialOpacity = 1.0f;
            }
            cbSet->pixelConstantBuf->ApplyChanges();
            context->PSSetConstantBuffers(0, 1, cbSet->pixelConstantBuf->GetAddressOf());
        }
        if (cbSet->emissionConstantBuf) {
            UpdateEmissionConstantBuffer(cbSet, object);
            context->PSSetConstantBuffers(3, 1, cbSet->emissionConstantBuf->GetAddressOf());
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

void MeshSystem::UpdateEmissionConstantBuffer(ConstantBufferSet *cbSet, const Object &object) {
    if (object.emissionLightIndex >= 0 &&
        lights &&
        object.emissionLightIndex < static_cast<int>(lights->size()) &&
        (*lights)[object.emissionLightIndex]) {
        cbSet->emissionConstantBuf->data.color = (*lights)[object.emissionLightIndex]->lightColor;
        cbSet->emissionConstantBuf->data.intensity = (*lights)[object.emissionLightIndex]->lightIntensity;
    } else {
        cbSet->emissionConstantBuf->data.color = {0.0f, 0.0f, 0.0f};
        cbSet->emissionConstantBuf->data.intensity = 0.0f;
    }
    cbSet->emissionConstantBuf->ApplyChanges();
}

void MeshSystem::SetBuffers(const MeshBuffers *meshBuffers, ID3D11Buffer *additionalBuffer) {
    UINT stride = sizeof(Vertex);
    UINT offset = 0;

    if (additionalBuffer) {
        UINT strides[2] = {sizeof(Vertex), sizeof(InstanceData)};
        UINT offsets[2] = {0, 0};
        ID3D11Buffer *vbs[2] = {meshBuffers->vertexBuffer, additionalBuffer};
        context->IASetVertexBuffers(0, 2, vbs, strides, offsets);
    } else {
        context->IASetVertexBuffers(0, 1, &meshBuffers->vertexBuffer, &stride, &offset);
    }
    context->IASetIndexBuffer(meshBuffers->indexBuffer, DXGI_FORMAT_R32_UINT, 0);
}

void MeshSystem::SortTransparentObjects(
    std::vector<Object> &objects,
    const DirectX::XMFLOAT3 &cameraPos) {
    if (objects.size() <= 1)
        return;

    DirectX::XMVECTOR cam = XMLoadFloat3(&cameraPos);

    std::sort(objects.begin(), objects.end(),
              [&](const Object &a, const Object &b) {
                  DirectX::XMMATRIX ma = XMLoadFloat4x4(&a.instances[0].worldMatrix);
                  DirectX::XMMATRIX mb = XMLoadFloat4x4(&b.instances[0].worldMatrix);

                  DirectX::XMVECTOR posA = ma.r[3];
                  DirectX::XMVECTOR posB = mb.r[3];

                  float distA = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(
                      DirectX::XMVectorSubtract(cam, posA)
                  ));
                  float distB = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(
                      DirectX::XMVectorSubtract(cam, posB)
                  ));
                  return distA > distB;
              });
}

void MeshSystem::SetLights(std::vector<Light *> *lightsVec) {
    lights = lightsVec;
}

void MeshSystem::ClearBuffers() {
    for (auto p: buffersList) {
        delete p;
    }
    buffersList.clear();

    for (auto m: materialsList) {
        delete m;
    }
    materialsList.clear();
}

MeshSystem::~MeshSystem() {
    nonInstancedObjects.clear();
    instancedObjects.clear();
    ClearBuffers();
}
