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
    float4 inTangent : TANGENT;
};

struct VS_OUTPUT
{
    float4 outPosition : SV_POSITION;
    float2 outTexCoord : TEXCOORD;
    float3 outNormal : NORMAL;
    float3 outWorldPos : WORLDPOSITION;

    float3 outTangent    : TANGENT;
    float3 outBitangent  : BITANGENT;
};


VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;
    float4 worldPos = mul(float4(input.inPos, 1.0f), world);
    output.outPosition = mul(worldPos, matr);
    output.outTexCoord = input.inTexCoord;
    output.outWorldPos = worldPos.xyz;

    float3 N = normalize(mul(float4(input.inNormal, 0.0f), (float3x3)world));
    float3 T = normalize(mul(float4(input.inTangent.xyz, 0.0f), (float3x3)world));
    float3 B = normalize(cross(N, T) * input.inTangent.w);



    output.outNormal = N;
    output.outTangent = T;
    output.outBitangent = B;

    return output;
}
