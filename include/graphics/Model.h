#ifndef MODEL_H
#define MODEL_H

#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBuffer.h"
#include "Shaders.h"
#include "Mesh.h"

class Model {
public:
    bool Initialize(const std::string filePath, ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader,
                    ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixelshader);

    void Draw(const DirectX::XMMATRIX &worldMatrix, const DirectX::XMMATRIX &viewProjectionMatrix,
        ID3D11RasterizerState *rsState);
    const std::vector<Mesh>& GetMeshes() const { return meshes; }

private:

    std::vector<Mesh> meshes;
    bool LoadModel(const std::string filePath);
    void ProcessNode(aiNode *node, const aiScene *scene, const DirectX::XMMATRIX &parentTransformMatrix);
    Mesh ProcessMesh(aiMesh *mesh, const aiScene *scene, const DirectX::XMMATRIX &TransformMatrix);
    TextureStorageType DetermineTextureStorageType(const aiScene* pScene, aiMaterial* pMat, unsigned int index, aiTextureType textureType);
    std::vector<Texture> LoadMaterialTextures(aiMaterial* pMaterial, aiTextureType textureType, const aiScene* pScene);

    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader> *cb_vs_vertexshader = nullptr;
    ConstantBuffer<CB_PS_pixelshader> *cb_ps_pixelshader = nullptr;
    std::string directory = "";
};
#endif //MODEL_H