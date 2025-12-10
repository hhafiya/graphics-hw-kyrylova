#define MAX_BONES 128

cbuffer MatrixBuffer : register(b0)
{
    matrix worldViewProj;
};

cbuffer BoneBuffer : register(b2)
{
    float4x4 boneMatrices[MAX_BONES];
};

cbuffer AnimationInfo : register(b3)
{
    int hasBones;
    int hasAnimation;
    float2 padding;
};

// Use consistent naming matching your main function signature
struct VS_INPUT
{
    float3 inPos : POSITION;
    uint4 inBoneIDs : BONEIDS;
    float4 inWeights : WEIGHTS;
};

struct VS_OUTPUT
{
    float4 outPosition : SV_POSITION;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    float4 localPos = float4(input.inPos, 1.0f);

    // --- SKINNING LOGIC ---
    if (hasBones == 1)
    {
        float4 skinnedPos = float4(0.0f, 0.0f, 0.0f, 0.0f);
        float totalWeight = 0.0f;

        for (int i = 0; i < 4; i++)
        {
            float weight = input.inWeights[i];
            if (weight > 0.0f)
            {
                uint boneIndex = input.inBoneIDs[i];

                if (boneIndex < MAX_BONES)
                {
                    float4x4 boneMatrix = boneMatrices[boneIndex];
                    skinnedPos += weight * mul(localPos, boneMatrix);
                    totalWeight += weight;
                }
            }
        }

        if (totalWeight > 0.0f)
        {
            localPos = skinnedPos;
        }
    }

    output.outPosition = mul(localPos, worldViewProj);

    return output;
}