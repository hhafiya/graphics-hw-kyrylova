cbuffer ViewProj : register(b0)
{
    float4x4 matr;
};

struct VS_INPUT
{
    float3 pos : POSITION;
};

struct VS_OUTPUT
{
    float4 pos : SV_POSITION;
    float3 texCoord : TEXCOORD0;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // Позиція без трансляції (сьогодні з камерою)
    float4 worldPos = float4(input.pos, 1.0f);

    // Застосувати матрицю view-proj
    output.pos = mul(worldPos, matr);
    output.pos.z = output.pos.w; // Зробити куб на дальній площині

    // Координати текстури для кубмапи
    output.texCoord = input.pos;

    return output;
}