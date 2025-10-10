#include "Model.h"
#include "WICTextureLoader.h"

bool Model::Initialize(const std::string filePath, ID3D11Device *m_device, ID3D11DeviceContext *m_deviceContext,
                       ConstantBuffer<CB_VS_vertexshader> &cb_vs_vershader,
                       ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixshader) {
    device = m_device;
    deviceContext = m_deviceContext;
    cb_vs_vertexshader = &cb_vs_vershader;
    cb_ps_pixelshader = &cb_ps_pixshader;

    try {
        // Vertex v[] =
        // {
        //     Vertex(-0.5f, -0.5f, -0.5f, 0.0f, 1.0f), //FRONT Bottom Left[0]
        //     Vertex(-0.5f, 0.5f, -0.5f, 0.0f, 0.0f), //FRONT Top Left[1]
        //     Vertex(0.5f, 0.5f, -0.5f, 1.0f, 0.0f), //FRONT Top Right[2]
        //     Vertex(0.5f, -0.5f, -0.5f, 1.0f, 1.0f), //FRONT Bottom Right[3]
        //     Vertex(-0.5f, -0.5f, 0.5f, 1.0f, 1.0f), //BACK Bottom Left[4]
        //     Vertex(-0.5f, 0.5f, 0.5f, 1.0f, 0.0f), //BACK Top Left[5]
        //     Vertex(0.5f, 0.5f, 0.5f, 0.0f, 0.0f), //BACK Top Right[6]
        //     Vertex(0.5f, -0.5f, 0.5f, 0.0f, 1.0f), //BACK Bottom Right[7]
        // };
        //
        // HRESULT hr = vertexBuffer.Initialize(device, v, ARRAYSIZE(v));
        //
        // COM_ERROR_IF_FAILED(hr, "Failed to initialize vertex buffer.");
        //
        // DWORD indices[] = {
        //     0, 1, 2, //FRONT
        //     0, 2, 3, //FRONT
        //     4, 7, 6, //BACK
        //     4, 6, 5, //BACK
        //     3, 2, 6, //RIGHT SIDE
        //     3, 6, 7, //RIGHT SIDE
        //     4, 5, 1, //LEFT SIDE
        //     4, 1, 0, //LEFT SIDE
        //     1, 5, 6, //TOP
        //     1, 6, 2, //TOP
        //     0, 3, 7, //BOTTOM
        //     0, 7, 4, //BOTTOM
        // };
        //
        // hr = indexBuffer.Initialize(device, indices, ARRAYSIZE(indices));
        // COM_ERROR_IF_FAILED(hr, "Failed to create indices buffer.");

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
                                              aiProcess_Triangulate | aiProcess_ConvertToLeftHanded);
    if (pScene == nullptr)
        return false;

    ProcessNode(pScene->mRootNode, pScene);
    return true;
}

void Model::ProcessNode(aiNode *node, const aiScene *scene) {
    for (UINT i = 0; i < node->mNumMeshes; i++) {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(ProcessMesh(mesh, scene));
    }

    for (UINT i = 0; i < node->mNumChildren; i++) {
        ProcessNode(node->mChildren[i], scene);
    }
}

Mesh Model::ProcessMesh(aiMesh *mesh, const aiScene *scene) {
    std::vector<Vertex> vertices;
    std::vector<DWORD> indices;

    for (UINT i = 0; i < mesh->mNumVertices; i++) {
        Vertex vertex;
        vertex.pos.x = mesh->mVertices[i].x;
        vertex.pos.y = mesh->mVertices[i].y;
        vertex.pos.z = mesh->mVertices[i].z;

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
    return Mesh(device, deviceContext, vertices, indices, textures);
}

void Model::Draw(const DirectX::XMMATRIX &worldMatrix, const DirectX::XMMATRIX &viewProjectionMatrix,
                 ID3D11RasterizerState *rsState) {
    cb_vs_vertexshader->data.matr = worldMatrix * viewProjectionMatrix;
    cb_vs_vertexshader->data.matr = XMMatrixTranspose(cb_vs_vertexshader->data.matr);
    cb_vs_vertexshader->ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, cb_vs_vertexshader->GetAddressOf());
    deviceContext->PSSetConstantBuffers(0, 1, cb_ps_pixelshader->GetAddressOf());

    cb_ps_pixelshader->data.alpha = 1.0f;
    cb_ps_pixelshader->ApplyChanges();

    deviceContext->RSSetState(rsState);
    // UINT offset = 0;
    // deviceContext->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), vertexBuffer.StridePtr(), &offset);
    // deviceContext->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT::DXGI_FORMAT_R32_UINT, 0);
    // deviceContext->DrawIndexed(indexBuffer.BufferSize(), 0, 0);

    for (int i = 0; i < meshes.size(); i++) {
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
                    materialTextures.push_back(Texture(device, Colors::UnloadedTextureColor, textureType));
                    return materialTextures;
                }
                materialTextures.push_back(Texture(device,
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
    if (materialTextures.size() == 0) {
        materialTextures.push_back(Texture(device, Colors::UnhandledTextureColor,
                                           aiTextureType::aiTextureType_DIFFUSE));
    }
    return materialTextures;
}


