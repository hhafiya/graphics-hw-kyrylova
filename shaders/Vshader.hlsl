#define MAX_BONES 128

cbuffer mycBuffer : register(b0)
{
    float4x4 matr;  // ViewProj matrix
};

cbuffer mycBufferWorld : register(b1)
{
    float4x4 world;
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

struct VS_INPUT
{
    float3 inPos : POSITION;
    float2 inTexCoord : TEXCOORD;
    float3 inNormal : NORMAL;
    float3 inTangent : TANGENT;
    float3 inBitangent : BITANGENT;
    uint4 inBoneIDs : BONEIDS;
    float4 inWeights : WEIGHTS;
};

struct VS_OUTPUT
{
    float4 outPosition : SV_POSITION;
    float2 outTexCoord : TEXCOORD;
    float3 outNormal : NORMAL;
    float3 outTangent :  TANGENT;
    float3 outBitangent : BITANGENT;
    float3 outWorldPos : WORLDPOSITION;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;
    
    float4 localPos = float4(input.inPos, 1.0f);
    float3 localNormal = input.inNormal;
    float3 localTangent = input.inTangent;
    float3 localBitangent = input.inBitangent;
    
    if (hasBones == 1)
    {
        float4 skinnedPos = float4(0.0f, 0.0f, 0.0f, 0.0f);
        float3 skinnedNormal = float3(0.0f, 0.0f, 0.0f);
        float3 skinnedTangent = float3(0.0f, 0.0f, 0.0f);
        float3 skinnedBitangent = float3(0.0f, 0.0f, 0.0f);
        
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
                    
                    float3x3 boneMatrix3x3 = (float3x3)boneMatrix;
                    skinnedNormal += weight * mul(localNormal, boneMatrix3x3);
                    skinnedTangent += weight * mul(localTangent, boneMatrix3x3);
                    skinnedBitangent += weight * mul(localBitangent, boneMatrix3x3);
                    
                    totalWeight += weight;
                }
            }
        }
        
        if (totalWeight > 0.0f)
        {
            localPos = skinnedPos;
            localNormal = skinnedNormal;
            localTangent = skinnedTangent;
            localBitangent = skinnedBitangent;
        }
    }

    float4 worldPos = mul(localPos, world);
    output.outWorldPos = worldPos. xyz;
    output.outPosition = mul(worldPos, matr);
    
    output.outTexCoord = input. inTexCoord;
    float3x3 world3x3 = (float3x3)world;
    output.outNormal = normalize(mul(localNormal, world3x3));
    output.outTangent = normalize(mul(localTangent, world3x3));
    output.outBitangent = normalize(mul(localBitangent, world3x3));

    return output;
}