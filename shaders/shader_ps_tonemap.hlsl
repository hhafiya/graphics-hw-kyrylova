cbuffer TonemapBuffer : register(b0)
{
    float exposure;
    float gamma;
    int tonemapMode; // 0 = Reinhard, 1 = ACES, 2 = Uncharted 2
    float padding;
};

struct PS_INPUT
{
    float4 position : SV_POSITION;
    float2 texCoord : TEXCOORD;
};

Texture2D hdrTexture : register(t0);
SamplerState hdrSampler : register(s0);

// Reinhard tonemapping - Simple and effective
float3 ReinhardTonemap(float3 color)
{
    return color / (1.0 + color);
}

// ACES Filmic tonemapping - Industry standard
float3 ACESFilm(float3 x)
{
    float a = 2.51f;
    float b = 0.03f;
    float c = 2.43f;
    float d = 0.59f;
    float e = 0.14f;
    return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

// Uncharted 2 tonemapping - Good highlight roll-off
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

// sRGB gamma correction
float3 GammaCorrection(float3 color, float gamma)
{
    return pow(color, float3(1.0 / gamma, 1.0 / gamma, 1.0 / gamma));
}

float4 main(PS_INPUT input) : SV_TARGET
{
    // Sample HDR color from the scene texture
    float3 hdrColor = hdrTexture.Sample(hdrSampler, input.texCoord).rgb;

    // Apply exposure adjustment
    float3 color = hdrColor * exposure;

    // Apply selected tonemapping operator
    if (tonemapMode == 0)
    {
        // Reinhard
        color = ReinhardTonemap(color);
    }
    else if (tonemapMode == 1)
    {
        // ACES Filmic (recommended)
        color = ACESFilm(color);
    }
    else if (tonemapMode == 2)
    {
        // Uncharted 2
        float W = 11.2;
        float exposureBias = 2.0;
        color = Uncharted2Tonemap(color * exposureBias);
        float3 whiteScale = 1.0 / Uncharted2Tonemap(float3(W, W, W));
        color = color * whiteScale;
    }

    // Apply gamma correction for sRGB output
    color = GammaCorrection(color, gamma);

    return float4(color, 1.0);
}