#include "Model.h"
#include "StringHelper.h"

DirectX::XMMATRIX ConvertToXMMATRIX(const aiMatrix4x4& m) {
    return DirectX::XMMATRIX(
        m.a1, m.b1, m.c1, m.d1,
        m.a2, m.b2, m.c2, m.d2,
        m.a3, m.b3, m.c3, m.d3,
        m.a4, m.b4, m.c4, m.d4
    );
}

bool Model::Initialize(const std::string& filePath, ID3D11Device *m_device, ID3D11DeviceContext *m_deviceContext,
                       ConstantBuffer<CB_VS_vertexshader> &cb_vs_vershader,
                       ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixshader) {
    device = m_device;
    deviceContext = m_deviceContext;
    cb_vs_vertexshader = &cb_vs_vershader;
    cb_ps_pixelshader = &cb_ps_pixshader;

    if (!LoadModel(filePath)) {
        ErrorLogger::Log("Failed to load the model.");
        return false;
    }
    return true;
}

bool Model::LoadModel(const std::string& filePath) {
    directory = StringHelper::GetDirectoryFromPath(filePath);

    // Check if GLTF
    isGLTFModel = (filePath.find(".gltf") != std::string::npos ||
                   filePath.find(".glb") != std::string::npos);

    Assimp::Importer importer;
    const aiScene* pScene = importer.ReadFile(filePath,
        aiProcess_Triangulate | aiProcess_ConvertToLeftHanded
        | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace);

    if (pScene == nullptr)
        return false;

    DirectX::XMMATRIX rootTransform = ConvertToXMMATRIX(pScene->mRootNode->mTransformation);

    if (isGLTFModel) {
        // GLTF typically works best with Identity, but if your GLTF models are also
        // consistently wrong (rotated/scaled incorrectly), you can try using the
        // standard inverse logic (same as else block) to strip the root transform.
        globalInverseTransform = DirectX::XMMatrixIdentity();
    } else {
        // For FBX: Strip the root transform so animations work in bind space
        globalInverseTransform = DirectX::XMMatrixInverse(nullptr, rootTransform);
    }

    // Load bone hierarchy
    LoadBoneHierarchy(pScene->mRootNode, -1);

    // Process meshes
    // FIX: Pass globalInverseTransform here instead of Identity.
    // This ensures static meshes have the Root Transform removed/applied
    // exactly the same way as the Bones.
    ProcessNode(pScene->mRootNode, pScene, globalInverseTransform);

    // Load animations if present
    if (pScene->HasAnimations()) {
        LoadAnimations(pScene);
    }

    // Initialize bone matrices
    finalBoneMatrices.resize(MAX_BONES, DirectX::XMMatrixIdentity());

    // Calculate initial pose
    CalculateBoneTransform(0.0f);

    return true;
}

void Model::ProcessNode(aiNode *node, const aiScene *scene, const DirectX::XMMATRIX &parentTransformMatrix) {
    DirectX::XMMATRIX nodeTransformMatrix = ConvertToXMMATRIX(node->mTransformation);
    DirectX::XMMATRIX globalTransform = nodeTransformMatrix * parentTransformMatrix;

    for (UINT i = 0; i < node->mNumMeshes; i++) {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(ProcessMesh(mesh, scene, globalTransform));
    }

    for (UINT i = 0; i < node->mNumChildren; i++) {
        ProcessNode(node->mChildren[i], scene, globalTransform);
    }
}

void Model::LoadBoneHierarchy(const aiNode* node, int parentIndex) {
    BoneNode boneNode;
    boneNode.name = node->mName.C_Str();
    boneNode.parentIndex = parentIndex;
    boneNode.transformation = ConvertToXMMATRIX(node->mTransformation);

    int currentIndex = static_cast<int>(boneHierarchy.size());
    boneHierarchy.push_back(boneNode);

    for (UINT i = 0; i < node->mNumChildren; i++) {
        LoadBoneHierarchy(node->mChildren[i], currentIndex);
    }
}

Mesh Model::ProcessMesh(aiMesh *mesh, const aiScene *scene, const DirectX:: XMMATRIX &transformMatrix) {
    std::vector<Vertex> vertices;
    std::vector<DWORD> indices;

    for (UINT i = 0; i < mesh->mNumVertices; i++) {
        Vertex vertex;
        vertex. pos. x = mesh->mVertices[i].x;
        vertex. pos.y = mesh->mVertices[i].y;
        vertex.pos.z = mesh->mVertices[i].z;

        if (mesh->HasNormals()) {
            vertex.normal.x = mesh->mNormals[i].x;
            vertex.normal.y = mesh->mNormals[i].y;
            vertex.normal.z = mesh->mNormals[i].z;
        } else {
            vertex.normal = {0.0f, 1.0f, 0.0f};
        }

        if (mesh->HasTangentsAndBitangents()) {
            vertex.tangent.x = mesh->mTangents[i].x;
            vertex.tangent. y = mesh->mTangents[i].y;
            vertex.tangent.z = mesh->mTangents[i].z;

            vertex.bitangent.x = mesh->mBitangents[i].x;
            vertex.bitangent.y = mesh->mBitangents[i].y;
            vertex.bitangent.z = mesh->mBitangents[i].z;
        } else {
            vertex.tangent = {1.0f, 0.0f, 0.0f};
            vertex.bitangent = {0.0f, 0.0f, 1.0f};
        }

        if (mesh->mTextureCoords[0]) {
            vertex. texCoord.x = mesh->mTextureCoords[0][i].x;
            vertex.texCoord.y = mesh->mTextureCoords[0][i].y;
        }

        // Ініціалізувати bone data
        for (int b = 0; b < 4; b++) {
            vertex.boneIDs[b] = 0;
            vertex.weights[b] = 0.0f;
        }

        vertices.push_back(vertex);
    }

    DirectX::XMMATRIX meshWorldMatrix = transformMatrix;

    if (mesh->HasBones()) {
        meshWorldMatrix = DirectX::XMMatrixIdentity();
        for (UINT i = 0; i < mesh->mNumBones; i++) {
            aiBone* aiBonePtr = mesh->mBones[i];
            std::string boneName(aiBonePtr->mName. C_Str());
            UINT boneIndex = 0;

            if (boneNameToIndex.find(boneName) == boneNameToIndex.end()) {
                boneIndex = boneCount++;
                boneNameToIndex[boneName] = boneIndex;

                BoneInfo bi;
                bi.offsetMatrix = ConvertToXMMATRIX(aiBonePtr->mOffsetMatrix);
                bi.finalTransform = DirectX::XMMatrixIdentity();
                boneInfo.push_back(bi);
            } else {
                boneIndex = boneNameToIndex[boneName];
            }

            for (UINT w = 0; w < aiBonePtr->mNumWeights; w++) {
                UINT vertexID = aiBonePtr->mWeights[w].mVertexId;
                float weight = aiBonePtr->mWeights[w].mWeight;

                if (vertexID < vertices.size()) {
                    vertices[vertexID].AddBoneData(boneIndex, weight);
                }
            }
        }
    }

    for (UINT i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for (UINT j = 0; j < face.mNumIndices; j++)
            indices.push_back(face.mIndices[j]);
    }

    std::vector<Texture> textures;
    aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

    auto diffuseMaps = LoadMaterialTextures(material, aiTextureType_DIFFUSE, scene);
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

    auto normalMaps = LoadMaterialTextures(material, aiTextureType_NORMALS, scene);
    if (normalMaps.empty())
        normalMaps = LoadMaterialTextures(material, aiTextureType_HEIGHT, scene);
    textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());

    auto metalMaps = LoadMaterialTextures(material, aiTextureType_METALNESS, scene);
    textures.insert(textures.end(), metalMaps.begin(), metalMaps.end());

    auto roughMaps = LoadMaterialTextures(material, aiTextureType_DIFFUSE_ROUGHNESS, scene);
    textures.insert(textures. end(), roughMaps.begin(), roughMaps.end());

    auto aoMaps = LoadMaterialTextures(material, aiTextureType_AMBIENT_OCCLUSION, scene);
    textures.insert(textures.end(), aoMaps.begin(), aoMaps.end());

    auto emissiveMaps = LoadMaterialTextures(material, aiTextureType_EMISSIVE, scene);
    textures.insert(textures.end(), emissiveMaps.begin(), emissiveMaps.end());

    auto opacityMaps = LoadMaterialTextures(material, aiTextureType_OPACITY, scene);
    textures.insert(textures.end(), opacityMaps.begin(), opacityMaps.end());

    float opacity = 1.0f;
    aiGetMaterialFloat(material, AI_MATKEY_OPACITY, &opacity);

    return Mesh{device, deviceContext, vertices, indices, textures, meshWorldMatrix, opacity};
}


std::vector<Texture> Model::LoadMaterialTextures(aiMaterial *pMaterial, aiTextureType textureType,
                                                 const aiScene *pScene) {
    std::vector<Texture> materialTextures;
    unsigned int textureCount = pMaterial->GetTextureCount(textureType);

    if (textureCount == 0) {
        aiColor3D aiColor(0.0f, 0.0f, 0.0f);
        switch (textureType) {
            case aiTextureType_DIFFUSE:
            case aiTextureType_BASE_COLOR:
                pMaterial->Get(AI_MATKEY_COLOR_DIFFUSE, aiColor);
            if (aiColor.IsBlack()) {
                materialTextures.emplace_back(device, Colors::UnloadedTextureColor, textureType);
            } else {
                materialTextures.emplace_back(device, Color(
                    static_cast<BYTE>(aiColor.r * 255.0f),
                    static_cast<BYTE>(aiColor.g * 255.0f),
                    static_cast<BYTE>(aiColor.b * 255.0f)
                ), textureType);
            }
            break;
            case aiTextureType_METALNESS: {
                float metalness = 0.0f;
                pMaterial->Get(AI_MATKEY_METALLIC_FACTOR, metalness);
                materialTextures.emplace_back(device, Color(
                    static_cast<BYTE>(metalness * 255.0f),
                    static_cast<BYTE>(metalness * 255.0f),
                    static_cast<BYTE>(metalness * 255.0f)
                ), textureType);
                break;
            }
            case aiTextureType_DIFFUSE_ROUGHNESS: {
                float roughness = 0.0f;
                pMaterial->Get(AI_MATKEY_ROUGHNESS_FACTOR, roughness);
                materialTextures.emplace_back(device, Color(
                    static_cast<BYTE>(roughness * 255.0f),
                    static_cast<BYTE>(roughness * 255.0f),
                    static_cast<BYTE>(roughness * 255.0f)
                ), textureType);
                break;
            }
            case aiTextureType_EMISSIVE: {
                pMaterial->Get(AI_MATKEY_COLOR_EMISSIVE, aiColor);
                if (!aiColor.IsBlack()) {
                    materialTextures.emplace_back(device, Color(
                        static_cast<BYTE>(aiColor.r * 255.0f),
                        static_cast<BYTE>(aiColor.g * 255.0f),
                        static_cast<BYTE>(aiColor.b * 255.0f)
                    ), textureType);
                }
                break;
            }
            default:
                break;
        }
        return materialTextures;
    }
    for (UINT i = 0; i < textureCount; i++) {
        aiString path;
        pMaterial->GetTexture(textureType, i, &path);
        std::string texturePath = path. C_Str();
        if (! texturePath.empty() && texturePath[0] == '*') {
            int idx = static_cast<int>(strtol(texturePath.c_str() + 1, nullptr, 10));
            if (idx >= 0 && idx < (int)pScene->mNumTextures) {
                const aiTexture* pTex = pScene->mTextures[idx];
                if (pTex) {
                    Texture embeddedTexture(device, deviceContext, pTex, textureType);
                    materialTextures. push_back(embeddedTexture);
                }
            }
        }
        else if (const aiTexture* pTex = pScene->GetEmbeddedTexture(texturePath.c_str())) {
            Texture embeddedTexture(device, deviceContext, pTex, textureType);
            materialTextures.push_back(embeddedTexture);
        }
        else if (texturePath.find('.') != std::string::npos) {
            std::string filename = directory + '\\' + texturePath;
            Texture diskTexture(device, deviceContext, filename, textureType);
            materialTextures.push_back(diskTexture);
        }
        else {
            materialTextures.emplace_back(device, Colors::UnhandledTextureColor, textureType);
        }
    }

    if (materialTextures.empty()) {
        materialTextures. emplace_back(device, Colors::UnhandledTextureColor, textureType);
    }
    return materialTextures;
}

void Model::CalculateBoneTransform(float animTime) {
    if (boneHierarchy.empty()) return;

    std::vector<DirectX::XMMATRIX> globalTransforms(boneHierarchy.size(), DirectX::XMMatrixIdentity());

    for (size_t i = 0; i < boneHierarchy.size(); i++) {
        const BoneNode& node = boneHierarchy[i];
        DirectX::XMMATRIX nodeTransform = node.transformation;

        // Check for animation data
        if (HasAnimations() && currentAnimation >= 0 &&
            currentAnimation < static_cast<int>(animations.size())) {
            AnimationClip& clip = animations[currentAnimation];
            auto it = clip.boneAnimations.find(node.name);
            if (it != clip.boneAnimations. end()) {
                const BoneAnimation& boneAnim = it->second;

                if (! boneAnim.positions.empty() ||
                    !boneAnim.rotations.empty() ||
                    !boneAnim. scales.empty()) {

                    DirectX::XMMATRIX scale = InterpolateScale(animTime, boneAnim);
                    DirectX::XMMATRIX rotation = InterpolateRotation(animTime, boneAnim);
                    DirectX:: XMMATRIX translation = InterpolatePosition(animTime, boneAnim);

                    nodeTransform = scale * rotation * translation;
                }
            }
        }

        // NO gltfCorrection here - removed!

        // Calculate global transformation
        if (node.parentIndex >= 0 && node.parentIndex < static_cast<int>(globalTransforms.size())) {
            globalTransforms[i] = nodeTransform * globalTransforms[node.parentIndex];
        } else {
            globalTransforms[i] = nodeTransform;
        }

        // Calculate final bone transformation
        auto boneIt = boneNameToIndex.find(node.name);
        if (boneIt != boneNameToIndex.end()) {
            UINT boneIndex = boneIt->second;
            if (boneIndex < boneInfo.size() && boneIndex < MAX_BONES) {
                finalBoneMatrices[boneIndex] = boneInfo[boneIndex].offsetMatrix *
                                               globalTransforms[i] *
                                               globalInverseTransform;
            }
        }
    }
}

void Model::UpdateAnimation(float deltaTime) {
    if (! HasBones()) return;

    if (HasAnimations() && isPlaying) {
        AnimationClip& clip = animations[currentAnimation];
        currentTime += deltaTime * clip.ticksPerSecond;
        currentTime = fmod(currentTime, clip.duration);
    }

    CalculateBoneTransform(currentTime);
}

void Model::LoadAnimations(const aiScene* scene) {
    for (UINT i = 0; i < scene->mNumAnimations; i++) {
        aiAnimation* anim = scene->mAnimations[i];

        AnimationClip clip;
        clip.name = anim->mName.C_Str();
        clip.duration = static_cast<float>(anim->mDuration);
        clip.ticksPerSecond = anim->mTicksPerSecond != 0 ?
            static_cast<float>(anim->mTicksPerSecond) : 25.0f;

        for (UINT j = 0; j < anim->mNumChannels; j++) {
            aiNodeAnim* channel = anim->mChannels[j];

            BoneAnimation boneAnim;
            boneAnim.boneName = channel->mNodeName.C_Str();

            for (UINT k = 0; k < channel->mNumPositionKeys; k++) {
                KeyPosition key;
                key.position. x = channel->mPositionKeys[k].mValue.x;
                key.position.y = channel->mPositionKeys[k].mValue.y;
                key.position.z = channel->mPositionKeys[k].mValue.z;
                key.timeStamp = static_cast<float>(channel->mPositionKeys[k].mTime);
                boneAnim.positions.push_back(key);
            }

            for (UINT k = 0; k < channel->mNumRotationKeys; k++) {
                KeyRotation key;
                // Assimp quaternion:  x, y, z, w
                key.rotation.x = channel->mRotationKeys[k].mValue.x;
                key. rotation.y = channel->mRotationKeys[k].mValue. y;
                key.rotation. z = channel->mRotationKeys[k].mValue.z;
                key.rotation.w = channel->mRotationKeys[k].mValue.w;
                key.timeStamp = static_cast<float>(channel->mRotationKeys[k].mTime);
                boneAnim.rotations.push_back(key);
            }

            for (UINT k = 0; k < channel->mNumScalingKeys; k++) {
                KeyScale key;
                key.scale. x = channel->mScalingKeys[k].mValue.x;
                key.scale.y = channel->mScalingKeys[k].mValue.y;
                key.scale.z = channel->mScalingKeys[k].mValue.z;
                key.timeStamp = static_cast<float>(channel->mScalingKeys[k].mTime);
                boneAnim.scales.push_back(key);
            }

            clip.boneAnimations[boneAnim.boneName] = boneAnim;
        }

        animations.push_back(clip);
    }
}


void Model::SetAnimation(int index) {
    if (index >= 0 && index < static_cast<int>(animations.size())) {
        currentAnimation = index;
        currentTime = 0.0f;
    }
}

void Model::SetAnimationTime(float time) {
    currentTime = time;
}


DirectX::XMMATRIX Model::InterpolatePosition(float animTime, const BoneAnimation& boneAnim) {
    if (boneAnim.positions. empty()) {
        return DirectX::XMMatrixTranslation(0, 0, 0);
    }

    if (boneAnim.positions. size() == 1) {
        const auto& pos = boneAnim. positions[0]. position;
        return DirectX:: XMMatrixTranslation(pos.x, pos.y, pos.z);
    }

    // Знайти два ключові кадри
    size_t index = 0;
    for (size_t i = 0; i < boneAnim.positions. size() - 1; i++) {
        if (animTime < boneAnim.positions[i + 1].timeStamp) {
            index = i;
            break;
        }
        index = i;
    }

    size_t nextIndex = index + 1;
    if (nextIndex >= boneAnim.positions.size()) {
        const auto& pos = boneAnim.positions[index].position;
        return DirectX::XMMatrixTranslation(pos.x, pos.y, pos.z);
    }

    float t1 = boneAnim.positions[index]. timeStamp;
    float t2 = boneAnim. positions[nextIndex].timeStamp;
    float factor = (t2 - t1 > 0.0001f) ? (animTime - t1) / (t2 - t1) : 0.0f;
    factor = std::clamp(factor, 0.0f, 1.0f);

    DirectX::XMVECTOR start = DirectX::XMLoadFloat3(&boneAnim.positions[index].position);
    DirectX::XMVECTOR end = DirectX::XMLoadFloat3(&boneAnim.positions[nextIndex].position);
    DirectX::XMVECTOR result = DirectX::XMVectorLerp(start, end, factor);

    DirectX::XMFLOAT3 pos;
    DirectX::XMStoreFloat3(&pos, result);
    return DirectX::XMMatrixTranslation(pos.x, pos.y, pos.z);
}

DirectX::XMMATRIX Model::InterpolateRotation(float animTime, const BoneAnimation& boneAnim) {
    if (boneAnim.rotations.empty()) {
        return DirectX::XMMatrixIdentity();
    }

    if (boneAnim.rotations.size() == 1) {
        DirectX::XMVECTOR quat = DirectX::XMLoadFloat4(&boneAnim.rotations[0].rotation);
        return DirectX::XMMatrixRotationQuaternion(quat);
    }

    size_t index = 0;
    for (size_t i = 0; i < boneAnim.rotations.size() - 1; i++) {
        if (animTime < boneAnim.rotations[i + 1].timeStamp) {
            index = i;
            break;
        }
        index = i;
    }

    size_t nextIndex = index + 1;
    if (nextIndex >= boneAnim. rotations.size()) {
        DirectX::XMVECTOR quat = DirectX::XMLoadFloat4(&boneAnim. rotations[index].rotation);
        return DirectX::XMMatrixRotationQuaternion(quat);
    }

    float t1 = boneAnim.rotations[index].timeStamp;
    float t2 = boneAnim.rotations[nextIndex].timeStamp;
    float factor = (t2 - t1 > 0.0001f) ? (animTime - t1) / (t2 - t1) : 0.0f;
    factor = std::clamp(factor, 0.0f, 1.0f);

    DirectX::XMVECTOR start = DirectX::XMLoadFloat4(&boneAnim.rotations[index].rotation);
    DirectX::XMVECTOR end = DirectX::XMLoadFloat4(&boneAnim.rotations[nextIndex].rotation);
    DirectX::XMVECTOR result = DirectX::XMQuaternionSlerp(start, end, factor);
    result = DirectX::XMQuaternionNormalize(result);

    return DirectX::XMMatrixRotationQuaternion(result);
}


DirectX::XMMATRIX Model::InterpolateScale(float animTime, const BoneAnimation& boneAnim) {
    if (boneAnim.scales.empty()) {
        return DirectX::XMMatrixScaling(1.0f, 1.0f, 1.0f);
    }

    if (boneAnim.scales.size() == 1) {
        const auto& s = boneAnim.scales[0].scale;
        return DirectX::XMMatrixScaling(s.x, s.y, s.z);
    }

    size_t index = 0;
    for (size_t i = 0; i < boneAnim.scales.size() - 1; i++) {
        if (animTime < boneAnim.scales[i + 1].timeStamp) {
            index = i;
            break;
        }
        index = i;
    }

    size_t nextIndex = index + 1;
    if (nextIndex >= boneAnim.scales.size()) {
        const auto& s = boneAnim.scales[index].scale;
        return DirectX::XMMatrixScaling(s.x, s.y, s.z);
    }

    float t1 = boneAnim.scales[index].timeStamp;
    float t2 = boneAnim.scales[nextIndex]. timeStamp;
    float factor = (t2 - t1 > 0.0001f) ? (animTime - t1) / (t2 - t1) : 0.0f;
    factor = std::clamp(factor, 0.0f, 1.0f);

    DirectX::XMVECTOR start = DirectX::XMLoadFloat3(&boneAnim.scales[index].scale);
    DirectX::XMVECTOR end = DirectX::XMLoadFloat3(&boneAnim. scales[nextIndex].scale);
    DirectX::XMVECTOR result = DirectX::XMVectorLerp(start, end, factor);

    DirectX::XMFLOAT3 scale;
    DirectX::XMStoreFloat3(&scale, result);
    return DirectX:: XMMatrixScaling(scale.x, scale.y, scale.z);
}