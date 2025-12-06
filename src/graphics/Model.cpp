#include "Model.h"
#include "StringHelper.h"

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
    Assimp::Importer importer;
    const aiScene *pScene = importer.ReadFile(filePath,
        aiProcess_Triangulate | aiProcess_ConvertToLeftHanded
        | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace);
    if (pScene == nullptr)
        return false;

    ProcessNode(pScene->mRootNode, pScene, DirectX::XMMatrixIdentity());
    return true;
}

void Model::ProcessNode(aiNode *node, const aiScene *scene, const DirectX::XMMATRIX &parentTransformMatrix) {
    aiMatrix4x4 aiMat = node->mTransformation;
    aiMat.Transpose();
    DirectX::XMMATRIX nodeTransformMatrix = XMLoadFloat4x4(reinterpret_cast<const DirectX::XMFLOAT4X4*>(&aiMat))
        * parentTransformMatrix;

    for (UINT i = 0; i < node->mNumMeshes; i++) {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(ProcessMesh(mesh, scene, nodeTransformMatrix));
    }

    for (UINT i = 0; i < node->mNumChildren; i++) {
        ProcessNode(node->mChildren[i], scene, nodeTransformMatrix);
    }
}

Mesh Model::ProcessMesh(aiMesh *mesh, const aiScene *scene, const DirectX::XMMATRIX &transformMatrix) {
    std::vector<Vertex> vertices;
    std::vector<DWORD> indices;

    for (UINT i = 0; i < mesh->mNumVertices; i++) {
        Vertex vertex;
        vertex.pos.x = mesh->mVertices[i].x;
        vertex.pos.y = mesh->mVertices[i].y;
        vertex.pos.z = mesh->mVertices[i].z;

        if (mesh->HasNormals()) {
            vertex.normal.x = mesh->mNormals[i].x;
            vertex.normal.y = mesh->mNormals[i].y;
            vertex.normal.z = mesh->mNormals[i].z;
        } else {
            vertex.normal = {0.0f, 1.0f, 0.0f};
        }

        if (mesh->HasTangentsAndBitangents()) {
            vertex.tangent. x = mesh->mTangents[i].x;
            vertex.tangent.y = mesh->mTangents[i].y;
            vertex.tangent.z = mesh->mTangents[i].z;

            vertex.bitangent.x = mesh->mBitangents[i].x;
            vertex.bitangent.y = mesh->mBitangents[i].y;
            vertex.bitangent.z = mesh->mBitangents[i].z;
        } else {
            vertex.tangent = {1.0f, 0.0f, 0.0f};
            vertex.bitangent = {0.0f, 0.0f, 1.0f};
        }

        if (mesh->mTextureCoords[0]) {
            vertex.texCoord.x = (float) mesh->mTextureCoords[0][i].x;
            vertex.texCoord.y = (float) mesh->mTextureCoords[0][i].y;
        }
        vertices.push_back(vertex);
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
    textures.insert(textures.end(), roughMaps.begin(), roughMaps.end());

    auto aoMaps = LoadMaterialTextures(material, aiTextureType_AMBIENT_OCCLUSION, scene);
    textures.insert(textures.end(), aoMaps.begin(), aoMaps.end());

    auto emissiveMaps = LoadMaterialTextures(material, aiTextureType_EMISSIVE, scene);
    textures.insert(textures.end(), emissiveMaps.begin(), emissiveMaps.end());

    auto opacityMaps = LoadMaterialTextures(material, aiTextureType_OPACITY, scene);
    textures.insert(textures.end(), opacityMaps.begin(), opacityMaps.end());

    float opacity = 1.0f;
    aiGetMaterialFloat(material, AI_MATKEY_OPACITY, &opacity);

    return Mesh{device, deviceContext, vertices, indices, textures, transformMatrix, opacity};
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