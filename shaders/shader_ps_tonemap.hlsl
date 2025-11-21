cbuffer TonemapBuffer : register(b0)
{
    float exposure;
    float gamma;
    int tonemapMode;
    float padding;
};

struct PS_INPUT
{
    float4 position : SV_POSITION;
    float2 texCoord : TEXCOORD;
};

Texture2D hdrTexture : register(t0);
SamplerState hdrSampler : register(s0);

float3 ReinhardTonemap(float3 color)
{
    return color / (1.0 + color * (1.0 / 2.0));
}

float3 RRTAndODTFit(float3 v)
{
    float3 a = v * (v + 0.0245786) - 0.000090537;
    float3 b = v * (0.983729 * v + 0.4329510) + 0.238081;
    return a / b;
}

float3 ACES_Tonemap(float3 color)
{
    const float3x3 ACESInputMat =
    {
        {0.59719, 0.35458, 0.04823},
        {0.07600, 0.90834, 0.01566},
        {0.02840, 0.13383, 0.83777}
    };

    const float3x3 ACESOutputMat =
    {
        {1.60475, -0.53108, -0.07367},
        {-0.10208,  1.10813, -0.00605},
        {-0.00327, -0.07276,  1.07602}
    };

    color = mul(ACESInputMat, color);
    color = RRTAndODTFit(color);
    color = mul(ACESOutputMat, color);

    return saturate(color);
}


float3 Uncharted2Tonemap(float3 x)
{
    float A = 0.15;
    float B = 0.50;
    float C = 0.10;
    float D = 0.20;
    float E = 0.02;
    float F = 0.30;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}

float3 GammaCorrection(float3 color, float gamma)
{
    return pow(color, float3(1.0 / gamma, 1.0 / gamma, 1.0 / gamma));
}

float4 main(PS_INPUT input) : SV_TARGET
{
    float3 hdrColor = hdrTexture.Sample(hdrSampler, input.texCoord).rgb;

    float3 color = hdrColor * exposure;

    if (tonemapMode == 0)
    {
        color = saturate(color);
        return float4(color, 1.0);
    }
    else if (tonemapMode == 1)
    {
        color = ReinhardTonemap(color);
    }
    else if (tonemapMode == 2)
    {
        color = ACES_Tonemap(color);
    }
    else if (tonemapMode == 3)
    {
        float W = 11.2;
        float exposureBias = 2.0;
        color = Uncharted2Tonemap(color * exposureBias);
        float3 whiteScale = 1.0 / Uncharted2Tonemap(float3(W, W, W));
        color = color * whiteScale;
    }
    color = GammaCorrection(color, gamma);
    return float4(color, 1.0);
}