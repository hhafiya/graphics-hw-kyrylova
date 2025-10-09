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
                    ID3D11ShaderResourceView *texture,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader,
                    ConstantBuffer<CB_PS_pixelshader> &cb_ps_pixelshader);

    void SetTexture(ID3D11ShaderResourceView * texture);

    void Draw(const DirectX::XMMATRIX &worldMatrix, const DirectX::XMMATRIX &viewProjectionMatrix, ID3D11RasterizerState *rsState);

private:

    std::vector<Mesh> meshes;

    bool LoadModel(const std::string filePath);

    void ProcessNode(aiNode *node, const aiScene *scene);

    Mesh ProcessMesh(aiMesh *mesh, const aiScene *scene);

    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader> *cb_vs_vertexshader = nullptr;
    ConstantBuffer<CB_PS_pixelshader> *cb_ps_pixelshader = nullptr;
    ID3D11ShaderResourceView *texture = nullptr;

    // VertexBuffer<Vertex> vertexBuffer;
    // IndexBuffer indexBuffer;
};
#endif //MODEL_H
