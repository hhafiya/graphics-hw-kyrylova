#include "MeshSystem.h"
#include "ErrorLogger.h"
#include "VertexBuffer.h"
#include "GameObject.h"
#include "Light.h"

bool MeshSystem::Initialize(ID3D11Device *dev, ID3D11DeviceContext *cont) {
    device = dev;
    context = cont;
    if (!InitializeBoneBuffers(dev, cont))
        return false;
    return instanceBuffer.Initialize(dev, 256);
}

bool MeshSystem::InitializeBoneBuffers(ID3D11Device* dev, ID3D11DeviceContext* deviceContext) {
    HRESULT hr = boneBuffer.Initialize(dev, deviceContext);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize bone constant buffer.");
        return false;
    }

    hr = animInfoBuffer.Initialize(dev, deviceContext);
    if (FAILED(hr)) {
        ErrorLogger::Log(hr, "Failed to initialize animation info constant buffer.");
        return false;
    }

    // Initialize bone matrices to identity
    for (int i = 0; i < MAX_BONES; i++) {
        boneBuffer.data.boneMatrices[i] = DirectX::XMMatrixIdentity();
    }
    boneBuffer.ApplyChanges();

    // Default:  no bones
    animInfoBuffer.data.hasBones = 0;
    animInfoBuffer. data.hasAnimation = 0;
    animInfoBuffer.ApplyChanges();

    boneBuffersInitialized = true;
    return true;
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
        const auto& textures = mesh.GetTextures();

        pmaterial->opacity = mesh.GetOpacity();
        for (const auto& tex : textures) {
            switch (tex.GetType()) {
                case aiTextureType_DIFFUSE:
                case aiTextureType_BASE_COLOR:
                    pmaterial->diffuseMap = &tex;
                    pmaterial->hasDiffuseMap = 1;
                    break;
                case aiTextureType_NORMALS:
                case aiTextureType_HEIGHT:
                    pmaterial->normalMap = &tex;
                    pmaterial->hasNormalMap = 1;
                    break;
                case aiTextureType_METALNESS:
                    pmaterial->metallicMap = &tex;
                    pmaterial->hasMetallicMap = 1;
                    break;
                case aiTextureType_DIFFUSE_ROUGHNESS:
                    pmaterial->roughnessMap = &tex;
                    pmaterial->hasRoughnessMap = 1;
                    break;
                case aiTextureType_AMBIENT_OCCLUSION:
                    pmaterial->aoMap = &tex;
                    pmaterial->hasAoMap = 1;
                    break;
                case aiTextureType_EMISSIVE:
                    pmaterial->emissiveMap = &tex;
                    pmaterial->hasEmissionMap = 1;
                    break;
                default: break;
            }
        }

        buffersList.push_back(pbuffer);
        materialsList.push_back(pmaterial);

        ObjectKey key{shaderProgram, pbuffer, pmaterial};
        keys.push_back(key);
    }
    return keys;
}

void MeshSystem::AddNonInstanced(const ObjectKey& key, const DirectX:: XMFLOAT4X4& worldMatr,
                                  ConstantBufferSet& cbSet,
                                  const GameObject* srcObj, int emissionLightIndex) {
    Object obj{};
    obj.key = key;
    obj.instances. push_back({worldMatr, &cbSet});
    obj.emissionLightIndex = emissionLightIndex;
    obj.sourceObject = srcObj;  // Store reference to source object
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

void MeshSystem::AddTransparent(const ObjectKey& key, const DirectX::XMFLOAT4X4& worldMatr,
                                 ConstantBufferSet& cbSet, const GameObject* srcObj) {
    Object obj{};
    obj.key = key;
    obj.instances.push_back({worldMatr, &cbSet});
    obj.sourceObject = srcObj;
    transparentObjects.push_back(std::move(obj));
}

// ... existing code ...

void MeshSystem::RenderNonInstanced(bool depthOnly, const DirectX::XMMATRIX* lightViewProj,
                                     ShaderProgram* overrideShader, bool clearAfterRender) {
    if (nonInstancedObjects.empty())
        return;

    ShaderProgram* lastShader = nullptr;
    const GameObject* lastSourceObj = nullptr;

    for (auto& object : nonInstancedObjects) {
        if (! object.key.meshBuffers || ! object.key.shaderProgram || object.instances.empty()) {
            ErrorLogger::Log("Non-instanced object misses buffer, shader or instances");
            continue;
        }
        if (depthOnly && object.emissionLightIndex >= 0) {
            continue;
        }

        ShaderProgram* activeShader = GetActiveShader(depthOnly, overrideShader, object.key.shaderProgram);
        if (activeShader != lastShader) {
            SetShaderAndLayout(activeShader, depthOnly);
            lastShader = activeShader;
        }

        ConstantBufferSet* cbSet = object.instances[0].cbSet;
        DirectX::XMMATRIX worldMatrix = DirectX::XMLoadFloat4x4(&object.instances[0].worldMatrix);

        // FIX: Always use localMatrix * worldMatrix.
        // In Model::ProcessMesh, you already set localMatrix to Identity for skinned meshes,
        // and to the correct Transform for static meshes.
        // The previous check 'if (hasBones)' was incorrectly skipping transformations
        // for static meshes that happened to be inside a Model with bones.
        DirectX::XMMATRIX finalMatrix = object.key.meshBuffers->localMatrix * worldMatrix;

        if (depthOnly && lightViewProj)
            finalMatrix *= *lightViewProj;

        SetVertexConstantBuffer(cbSet, finalMatrix, depthOnly);

        if (object.sourceObject != lastSourceObj) {
            SetBoneConstantBuffers(object.sourceObject);
            lastSourceObj = object. sourceObject;
        }

        if (! depthOnly) {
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

    ShaderProgram* lastShader = nullptr;
    const GameObject* lastSourceObj = nullptr;
    DirectX::XMFLOAT3 cameraPos = camera. GetPositionFloat3();
    SortTransparentObjects(transparentObjects, cameraPos);
    EnableTransparentState();

    for (auto& object : transparentObjects) {
        if (!object.key.meshBuffers || !object.key.shaderProgram || object.instances.empty())
            continue;

        ShaderProgram* activeShader = object.key.shaderProgram;
        if (activeShader != lastShader) {
            SetShaderAndLayout(activeShader, false);
            lastShader = activeShader;
        }

        ConstantBufferSet* cbSet = object.instances[0].cbSet;
        DirectX::XMMATRIX world = DirectX::XMLoadFloat4x4(&object.instances[0].worldMatrix);

        // FIX: Same fix for transparent objects
        DirectX::XMMATRIX finalMatrix = object.key.meshBuffers->localMatrix * world;

        SetVertexConstantBuffer(cbSet, finalMatrix, false);

        if (object.sourceObject != lastSourceObj) {
            SetBoneConstantBuffers(object.sourceObject);
            lastSourceObj = object.sourceObject;
        }

        SetPixelResources(cbSet, object);

        SetBuffers(object.key.meshBuffers);
        context->DrawIndexed(object.key.meshBuffers->indexCount, 0, 0);
    }

    DisableTransparentState();
    transparentObjects.clear();
}

// ... existing code ...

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

void MeshSystem:: CreateNonInstanced(const GameObject& obj, const std::vector<ObjectKey>& keys,
                                     ConstantBufferSet& cbSet, int emissionLightIndex) {
    DirectX::XMMATRIX objWorld = obj.GetWorldMatrix();
    DirectX::XMFLOAT4X4 worldF{};
    DirectX::XMStoreFloat4x4(&worldF, objWorld);

    for (auto& key : keys) {
        if (key.materials && key.materials->opacity < 1.0f) {
            AddTransparent(key, worldF, cbSet, &obj);  // Pass pointer to obj
        } else {
            AddNonInstanced(key, worldF, cbSet, &obj, emissionLightIndex);  // Pass pointer to obj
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
            cbSet->pixelConstantBuf->data.usePBR = usePBR ? 1 : 0;
            if (object.key.materials) {
                cbSet->pixelConstantBuf->data.materialOpacity = object.key.materials->opacity;
                cbSet->pixelConstantBuf->data.hasDiffuseMap = object.key.materials->hasDiffuseMap;
                cbSet->pixelConstantBuf->data.hasNormalMap = object.key.materials->hasNormalMap;
                cbSet->pixelConstantBuf->data.hasMetallicMap = object.key.materials->hasMetallicMap;
                cbSet->pixelConstantBuf->data.hasRoughnessMap = object.key.materials->hasRoughnessMap;
                cbSet->pixelConstantBuf->data.hasAoMap = object.key.materials->hasAoMap;
                cbSet->pixelConstantBuf->data.hasEmissionMap = object.key.materials->hasEmissionMap;
            } else {
                cbSet->pixelConstantBuf->data.materialOpacity = 1.0f;
                cbSet->pixelConstantBuf->data.hasDiffuseMap = 0;
                cbSet->pixelConstantBuf->data.hasNormalMap = 0;
                cbSet->pixelConstantBuf->data.hasMetallicMap = 0;
                cbSet->pixelConstantBuf->data.hasRoughnessMap = 0;
                cbSet->pixelConstantBuf->data.hasAoMap = 0;
                cbSet->pixelConstantBuf->data.hasEmissionMap = 0;
            }
            cbSet->pixelConstantBuf->ApplyChanges();
            context->PSSetConstantBuffers(0, 1, cbSet->pixelConstantBuf->GetAddressOf());
        }
        if (cbSet->emissionConstantBuf) {
            UpdateEmissionConstantBuffer(cbSet, object);
            context->PSSetConstantBuffers(3, 1, cbSet->emissionConstantBuf->GetAddressOf());
        }
    }
    ID3D11ShaderResourceView* srvs[6] = {
        (object.key.materials && object.key.materials->diffuseMap) ? object.key.materials->diffuseMap->GetSRV() : nullptr,
        (object.key.materials && object.key.materials->normalMap) ? object.key.materials->normalMap->GetSRV() : nullptr,
        (object.key.materials && object.key.materials->metallicMap) ? object.key.materials->metallicMap->GetSRV() : nullptr,
        (object.key.materials && object.key.materials->roughnessMap) ?  object.key.materials->roughnessMap->GetSRV() : nullptr,
        (object.key.materials && object.key.materials->aoMap) ? object.key. materials->aoMap->GetSRV() : nullptr,
        (object.key.materials && object.key.materials->emissiveMap) ? object.key.materials->emissiveMap->GetSRV() : nullptr
    };
    context->PSSetShaderResources(0, 6, srvs);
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

void MeshSystem::SetBoneConstantBuffers(const GameObject* sourceObj) {
    if (!boneBuffersInitialized) {
        return;
    }

    // Check if this object has bones
    if (sourceObj && sourceObj->HasBones()) {
        const Model& model = sourceObj->GetModel();
        const auto& matrices = model.GetFinalBoneMatrices();

        // Copy bone matrices (transposed for HLSL)
        for (size_t i = 0; i < matrices.size() && i < MAX_BONES; i++) {
            boneBuffer.data.boneMatrices[i] = DirectX::XMMatrixTranspose(matrices[i]);
        }
        boneBuffer.ApplyChanges();

        // Set animation info
        animInfoBuffer.data.hasBones = 1;
        animInfoBuffer.data.hasAnimation = sourceObj->HasAnimations() ? 1 : 0;
        animInfoBuffer.ApplyChanges();
    } else {
        // No bones - shader will skip skinning
        animInfoBuffer.data.hasBones = 0;
        animInfoBuffer.data.hasAnimation = 0;
        animInfoBuffer.ApplyChanges();
    }

    // Bind constant buffers to vertex shader slots 2 and 3
    context->VSSetConstantBuffers(2, 1, boneBuffer.GetAddressOf());
    context->VSSetConstantBuffers(3, 1, animInfoBuffer.GetAddressOf());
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
