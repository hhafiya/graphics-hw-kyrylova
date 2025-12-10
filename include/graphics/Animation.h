#ifndef ANIMATION_H
#define ANIMATION_H

#include <DirectXMath.h>
#include <string>
#include <vector>
#include <map>
#include <assimp/scene.h>

static const int MAX_BONES = 128;

struct BoneInfo {
    DirectX::XMMATRIX offsetMatrix;      // Transforms from mesh space to bone space
    DirectX:: XMMATRIX finalTransform;    // Final transformation to apply
};

struct KeyPosition {
    DirectX::XMFLOAT3 position;
    float timeStamp;
};

struct KeyRotation {
    DirectX:: XMFLOAT4 rotation; // Quaternion
    float timeStamp;
};

struct KeyScale {
    DirectX::XMFLOAT3 scale;
    float timeStamp;
};

struct BoneAnimation {
    std::string boneName;
    std::vector<KeyPosition> positions;
    std::vector<KeyRotation> rotations;
    std::vector<KeyScale> scales;
};

struct AnimationClip {
    std::string name;
    float duration;
    float ticksPerSecond;
    std::map<std::string, BoneAnimation> boneAnimations;
};

struct BoneNode {
    std::string name;
    DirectX::XMMATRIX transformation;
    int parentIndex;
};


#endif //ANIMATION_H
