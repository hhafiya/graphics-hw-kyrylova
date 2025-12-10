#ifndef MODEL_H
#define MODEL_H

#include <map>
#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBuffer.h"
#include "Shaders.h"
#include "Mesh.h"

class Model {
public:
    bool Initialize(const std::string& filePath, ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader,
                    ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixelshader);
    [[nodiscard]] const std::vector<Mesh>& GetMeshes() const { return meshes; }

private:

    std::vector<Mesh> meshes;
    bool LoadModel(const std::string& filePath);
    void ProcessNode(aiNode *node, const aiScene *scene, const DirectX::XMMATRIX &parentTransformMatrix);
    Mesh ProcessMesh(aiMesh *mesh, const aiScene *scene, const DirectX::XMMATRIX &TransformMatrix);
    std::vector<Texture> LoadMaterialTextures(aiMaterial* pMaterial, aiTextureType textureType, const aiScene* pScene);

    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader> *cb_vs_vertexshader = nullptr;
    ConstantBuffer<CB_PS_pixelshader> *cb_ps_pixelshader = nullptr;
    std::string directory{};

    struct BoneInfo {
        DirectX::XMMATRIX offsetMatrix;
        DirectX::XMMATRIX finalTransform;
    };

    std::map<std::string, UINT> boneNameToIndex;
    std::vector<BoneInfo> boneInfo;
    UINT boneCount = 0;
};
#endif //MODEL_H