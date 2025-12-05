#ifndef TEXTURE_H
#define TEXTURE_H
#include <d3d11.h>
#include <wrl/client.h>
#include "Color.h"
#include <assimp/material.h>
#include <assimp/scene.h>
#include <vector>

enum class TextureStorageType
{
    Invalid,
    None,
    EmbeddedIndexCompressed,
    EmbeddedIndexNonCompressed,
    EmbeddedCompressed,
    EmbeddedNonCompressed,
    Disk
};

class Texture
{
public:
    Texture() = default;
    Texture(ID3D11Device *device, const Color &color, aiTextureType type);
    Texture(ID3D11Device *device, const Color *colorData, UINT width, UINT height, aiTextureType type);
    Texture(ID3D11Device * device, ID3D11DeviceContext *deviceContext, const std::string & filePath, aiTextureType type);
    Texture(ID3D11Device* device, ID3D11DeviceContext* deviceContext, const aiTexture* pTex, aiTextureType m_type);
    aiTextureType GetType();
    ID3D11ShaderResourceView *GetTextureResourceView();
    ID3D11ShaderResourceView **GetTextureResourceViewAddress();

    void SetSRV(ID3D11ShaderResourceView* srv, aiTextureType type = aiTextureType_DIFFUSE);
    [[nodiscard]] ID3D11ShaderResourceView* GetSRV() const { return textureView.Get(); }
    [[nodiscard]] aiTextureType GetType() const { return type; }
    [[nodiscard]] ID3D11Resource* GetResource() const { return texture.Get(); }

private:
    void Initialize1x1ColorTexture(ID3D11Device *device, const Color &colorData, aiTextureType type);
    void InitializeColorTexture(ID3D11Device *device, const Color *colorData, UINT width, UINT height, aiTextureType type);
    static UINT GetTextureLoadFlags(aiTextureType textureType);
    Microsoft::WRL::ComPtr<ID3D11Resource> texture = nullptr;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> textureView = nullptr;
    aiTextureType type = aiTextureType::aiTextureType_DIFFUSE;
};
#endif //TEXTURE_H
