cbuffer ViewProjectionBuffer : register(b0)
{
    matrix viewProj;
};

struct VS_INPUT
{
    float3 inPos : POSITION;
    float2 inTexCoord : TEXCOORD;
    float3 inNormal : NORMAL;
    float4 inTangent : TANGENT;

    float4 instanceRow0 : INSTANCEWORLD0;
    float4 instanceRow1 : INSTANCEWORLD1;
    float4 instanceRow2 : INSTANCEWORLD2;
    float4 instanceRow3 : INSTANCEWORLD3;
};

struct VS_OUTPUT
{
    float4 outPosition : SV_POSITION;
    float2 outTexCoord : TEXCOORD;
    float3 outNormal : NORMAL;
    float3 outWorldPos : WORLDPOSITION;

    float3 outTangent   : TANGENT;
    float3 outBitangent : BITANGENT;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // Збираємо матрицю світу з рядків
    float4x4 worldMatrix =
    {
        input.instanceRow0,
        input.instanceRow1,
        input.instanceRow2,
        input.instanceRow3
    };

    float4 worldPos = mul(float4(input.inPos, 1.0f), worldMatrix);
    output.outWorldPos = worldPos.xyz;
    output.outPosition = mul(worldPos, viewProj);

    float3 N = normalize(mul(float4(input.inNormal, 0.0f), (float3x3)worldMatrix));
    float3 T = normalize(mul(float4(input.inTangent.xyz, 0.0f), (float3x3)worldMatrix));
    float3 B = normalize(cross(N, T) * input.inTangent.w);

    output.outNormal = N;
    output.outTangent = T;
    output.outBitangent = B;

    output.outTexCoord = input.inTexCoord;

    return output;
}
