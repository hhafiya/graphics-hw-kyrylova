#ifndef MODEL_H
#define MODEL_H

#include <vector>
#include <string>
#include <map>
#include "Mesh.h"
#include "Animation.h"
#include "ConstantBuffer.h"

class Model {
public:
    bool Initialize(const std::string& filePath, ID3D11Device* device,
                    ID3D11DeviceContext* deviceContext,
                    ConstantBuffer<CB_VS_vertexshader>& cb_vs_vertexshader,
                    ConstantBuffer<CB_PS_pixelshader>& cb_ps_pixelshader);

    // Animation methods
    bool HasBones() const { return boneCount > 0; }
    bool HasAnimations() const { return !animations.empty(); }
    bool IsAnimated() const { return HasBones() && HasAnimations(); }

    void UpdateAnimation(float deltaTime);
    void SetAnimation(int index);
    void SetAnimationTime(float time);

    const std::vector<DirectX::XMMATRIX>& GetFinalBoneMatrices() const { return finalBoneMatrices; }
    UINT GetBoneCount() const { return boneCount; }

    std::vector<Mesh>& GetMeshes() { return meshes; }
    const std::vector<Mesh>& GetMeshes() const { return meshes; }

private:
    bool LoadModel(const std::string& filePath);
    void ProcessNode(aiNode* node, const aiScene* scene, const DirectX::XMMATRIX& parentTransform);
    Mesh ProcessMesh(aiMesh* mesh, const aiScene* scene, const DirectX::XMMATRIX& transformMatrix);
    std::vector<Texture> LoadMaterialTextures(aiMaterial* material, aiTextureType type, const aiScene* scene);

    // Animation loading
    void LoadAnimations(const aiScene* scene);
    void LoadBoneHierarchy(const aiNode* node, int parentIndex);
    void CalculateBoneTransform(float animTime);

    DirectX::XMMATRIX InterpolatePosition(float animTime, const BoneAnimation& boneAnim);
    DirectX::XMMATRIX InterpolateRotation(float animTime, const BoneAnimation& boneAnim);
    DirectX::XMMATRIX InterpolateScale(float animTime, const BoneAnimation& boneAnim);

    // DirectX resources
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader>* cb_vs_vertexshader = nullptr;
    ConstantBuffer<CB_PS_pixelshader>* cb_ps_pixelshader = nullptr;

    std::vector<Mesh> meshes;
    std::string directory;

    // Bone data
    std::map<std::string, UINT> boneNameToIndex;
    std::vector<BoneInfo> boneInfo;
    UINT boneCount = 0;

    // Animation data
    std::vector<AnimationClip> animations;
    std::vector<BoneNode> boneHierarchy;
    std::vector<DirectX::XMMATRIX> finalBoneMatrices;
    DirectX::XMMATRIX globalInverseTransform{};

    int currentAnimation = 0;
    float currentTime = 0.0f;
    bool isPlaying = true;

    bool isGLTFModel = false;                                    // Flag to know if current model is GLTF
    DirectX::XMMATRIX gltfCorrection = DirectX:: XMMatrixIdentity();
};

#endif // MODEL_H