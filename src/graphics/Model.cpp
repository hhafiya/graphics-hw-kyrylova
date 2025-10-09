#include "Model.h"
#include "WICTextureLoader.h"

bool Model::Initialize(const std::string filePath, ID3D11Device *m_device, ID3D11DeviceContext *m_deviceContext,
                       ID3D11ShaderResourceView *m_texture,
                       ConstantBuffer<CB_VS_vertexshader> &cb_vs_vershader,
                       ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixshader) {
    device = m_device;
    deviceContext = m_deviceContext;
    texture = m_texture;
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

void Model::SetTexture(ID3D11ShaderResourceView *m_texture) {
    texture = m_texture;
}

bool Model::LoadModel(const std::string filePath) {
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
    return Mesh(device, deviceContext, vertices, indices);
}

void Model::Draw(const DirectX::XMMATRIX &worldMatrix, const DirectX::XMMATRIX &viewProjectionMatrix,
                 ID3D11RasterizerState *rsState) {
    cb_vs_vertexshader->data.matr = worldMatrix * viewProjectionMatrix;
    cb_vs_vertexshader->data.matr = XMMatrixTranspose(cb_vs_vertexshader->data.matr);
    cb_vs_vertexshader->ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, cb_vs_vertexshader->GetAddressOf());
    deviceContext->PSSetConstantBuffers(0, 1, cb_ps_pixelshader->GetAddressOf());

    cb_ps_pixelshader->data.alpha = 0.8f;
    cb_ps_pixelshader->ApplyChanges();

    deviceContext->RSSetState(rsState);
    deviceContext->PSSetShaderResources(0, 1, &texture); //Set Texture
    // UINT offset = 0;
    // deviceContext->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), vertexBuffer.StridePtr(), &offset);
    // deviceContext->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT::DXGI_FORMAT_R32_UINT, 0);
    // deviceContext->DrawIndexed(indexBuffer.BufferSize(), 0, 0);

    for (int i = 0; i < meshes.size(); i++) {
        meshes[i].Draw();
    }
}
