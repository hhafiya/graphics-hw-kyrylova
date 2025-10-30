#include "Model.h"

bool Model::Initialize(const std::string filePath, ID3D11Device *m_device, ID3D11DeviceContext *m_deviceContext,
                       ConstantBuffer<CB_VS_vertexshader> &cb_vs_vershader,
                       ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixshader) {
    device = m_device;
    deviceContext = m_deviceContext;
    cb_vs_vertexshader = &cb_vs_vershader;
    cb_ps_pixelshader = &cb_ps_pixshader;

    try {
        if (!LoadModel(filePath)) {
            return false;
        }
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }
    return true;
}

bool Model::LoadModel(const std::string filePath) {
    directory = StringHelper::GetDirectoryFromPath(filePath);
    Assimp::Importer importer;
    const aiScene *pScene = importer.ReadFile(filePath,
        aiProcess_Triangulate | aiProcess_ConvertToLeftHanded | aiProcess_GenSmoothNormals);
    if (pScene == nullptr)
        return false;

    ProcessNode(pScene->mRootNode, pScene, DirectX::XMMatrixIdentity());
    return true;
}

void Model::ProcessNode(aiNode *node, const aiScene *scene, const DirectX::XMMATRIX &parentTransformMatrix) {
    DirectX::XMMATRIX nodeTransformMatrix = DirectX::XMMatrixTranspose(DirectX::XMMATRIX(&node->mTransformation.a1)) * parentTransformMatrix;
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
    std::vector<Texture> diffuseTextures = LoadMaterialTextures(material, aiTextureType::aiTextureType_DIFFUSE, scene);
    textures.insert(textures.end(), diffuseTextures.begin(), diffuseTextures.end());
    return Mesh(device, deviceContext, vertices, indices, textures, transformMatrix);
}

void Model::Draw(const DirectX::XMMATRIX &worldMatrix, const DirectX::XMMATRIX &viewProjectionMatrix,
                 ID3D11RasterizerState *rsState) {
    cb_ps_pixelshader->ApplyChanges();

    deviceContext->RSSetState(rsState);

    for (int i = 0; i < meshes.size(); i++) {
        cb_vs_vertexshader->data.matr = meshes[i].GetTransformMatrix() * worldMatrix;
        cb_vs_vertexshader->data.matr = XMMatrixTranspose(cb_vs_vertexshader->data.matr);
        cb_vs_vertexshader->ApplyChanges();
        meshes[i].Draw();
    }
}

TextureStorageType Model::DetermineTextureStorageType(const aiScene *pScene, aiMaterial *pMat, unsigned int index,
                                                      aiTextureType textureType) {
    if (pMat->GetTextureCount(textureType) == 0)
        return TextureStorageType::None;

    aiString path;
    pMat->GetTexture(textureType, index, &path);
    std::string texturePath = path.C_Str();
    if (texturePath[0] == '*') {
        if (pScene->mTextures[0]->mHeight == 0) {
            return TextureStorageType::EmbeddedIndexCompressed;
        } else {
            assert("SUPPORT DOES NOT EXIST YET FOR INDEXED NON COMPRESSED TEXTURES!" && 0);
            return TextureStorageType::EmbeddedIndexNonCompressed;
        }
    }
    if (auto pTex = pScene->GetEmbeddedTexture(texturePath.c_str())) {
        if (pTex->mHeight == 0) {
            return TextureStorageType::EmbeddedCompressed;
        } else {
            assert("SUPPORT DOES NOT EXIST YET FOR EMBEDDED NON COMPRESSED TEXTURES!" && 0);
            return TextureStorageType::EmbeddedNonCompressed;
        }
    }
    if (texturePath.find('.') != std::string::npos) {
        return TextureStorageType::Disk;
    }
    return TextureStorageType::None;
}

std::vector<Texture> Model::LoadMaterialTextures(aiMaterial *pMaterial, aiTextureType textureType,
                                                 const aiScene *pScene) {
    std::vector<Texture> materialTextures;
    TextureStorageType storetype = TextureStorageType::Invalid;
    unsigned int textureCount = pMaterial->GetTextureCount(textureType);

    if (textureCount == 0)
    {
        storetype = TextureStorageType::None;
        aiColor3D aiColor(0.0f, 0.0f, 0.0f);
        switch (textureType) {
            case aiTextureType_DIFFUSE:
                pMaterial->Get(AI_MATKEY_COLOR_DIFFUSE, aiColor);
                if (aiColor.IsBlack())
                {
                    materialTextures.emplace_back(Texture(device, Colors::UnloadedTextureColor, textureType));
                    return materialTextures;
                }
                materialTextures.emplace_back(Texture(device,
                                                   Color(aiColor.r * 255, aiColor.g * 255, aiColor.b * 255),
                                                   textureType));
                return materialTextures;
        }
    } else {
        for (UINT i = 0; i < textureCount; i++) {
            aiString path;
            pMaterial->GetTexture(textureType, i, &path);
            TextureStorageType storetype = DetermineTextureStorageType(pScene, pMaterial, i, textureType);
            switch (storetype) {
                case TextureStorageType::Disk: {
                    std::string filename = directory + '\\' + path.C_Str();
                    Texture diskTexture(device, filename, textureType);
                    materialTextures.push_back(diskTexture);
                    break;
                }
            }
        }

    }
    if (materialTextures.empty()) {
        materialTextures.emplace_back(Texture(device, Colors::UnhandledTextureColor,
                                           aiTextureType::aiTextureType_DIFFUSE));
    }
    return materialTextures;
}