cbuffer mycBuffer : register(b0)
{
    float4x4 matr;
};

cbuffer mycBufferWorld : register(b1)
{
    float4x4 world;
};

struct VS_INPUT
{
    float3 inPos : POSITION;
    float2 inTexCoord : TEXCOORD;
    float3 inNormal : NORMAL;
    float3 inTangent : TANGENT;
    float3 inBitangent : BITANGENT;
};

struct VS_OUTPUT
{
    float4 outPosition : SV_POSITION;
    float2 outTexCoord : TEXCOORD;
    float3 outNormal : NORMAL;
    float3 outTangent : TANGENT;
    float3 outBitangent : BITANGENT;
    float3 outWorldPos : WORLDPOSITION;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    float4 worldPos = mul(float4(input.inPos, 1.0f), world);
    output.outWorldPos = worldPos.xyz;
    output.outPosition = mul(worldPos, matr);
    output.outTexCoord = input.inTexCoord;

    float3x3 world3x3 = (float3x3)world;

    output.outNormal = normalize(mul(input.inNormal, world3x3));
    output.outTangent = normalize(mul(input.inTangent, world3x3));
    output.outBitangent = normalize(mul(input.inBitangent, world3x3));

    return output;
}

