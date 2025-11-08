cbuffer pixelBuffer : register(b0)
{
    float ambientIntensity;
    float3 ambientColor;

    float3 cameraPosition;
    float specularIntensity;

    float specularPower;
    float3 padding1;
};

// Point light
struct PointLightData
{
    float3 dynamicLightColor;
    float dynamicLightIntensity;

    float3 dynamicLightPosition;
    float dynamicLightAttenuation_A;

    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;

    int specularEnabled;
    float padding2;
};

cbuffer PointLightsBuffer : register(b1)
{
    int pointLightCount;
    float3 padding3;
    PointLightData pointLights[8];
};

// Directional light
struct DirectionalLightData
{
    float3 dynamicLightColor;
    float dynamicLightIntensity;

    float3 dynamicLightDirection;
    int specularEnabled;
};

cbuffer DirectionalLightsBuffer : register(b2)
{
    int dirLightCount;
    float3 padding5;
    DirectionalLightData dirLights[1];
};

// Spot light
struct SpotLightData
{
    float3 dynamicLightColor;
    float dynamicLightIntensity;

    float3 dynamicLightPosition;
    float dynamicLightAttenuation_A;

    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;
    float dynamicLightSpotCutoff;
    float padding6;
    float3 dynamicLightDirection;
    int specularEnabled;
};

cbuffer SpotLightsBuffer : register(b3)
{
    int spotLightCount;
    float3 padding8;
    SpotLightData spotLights[8];
};

cbuffer CB_Shadow : register(b4)
{
    float4x4 lightViewProj;
    float4x4 lightViewProjBias;
    float3 lightDir;
    float shadowBias;
    int shadowMode;
    float3 padding9;
};

struct PS_INPUT
{
    float4 inPosition : SV_POSITION;
    float2 inTexCoord : TEXCOORD;
    float3 inNormal : NORMAL;
    float3 inWorldPos : WORLDPOSITION;
};

Texture2D objTexture : TEXTURE : register(t0);
SamplerState objSamplerState : SAMPLER : register(s0);

Texture2D shadowMap : register(t1);
SamplerComparisonState shadowSampler : register(s1);
SamplerState shadowSamplerRegular : register(s2);

float ComputeSpecularTerm(float3 surfaceNormal, float3 lightDirection, float3 viewDirection, float specularStrength, float shininess)
{
    float3 halfwayDirection = normalize(lightDirection + viewDirection);
    float normalToHalfwayDot = max(dot(surfaceNormal, halfwayDirection), 0.0f);
    float specularFactor = pow(normalToHalfwayDot, shininess);
    return specularStrength * specularFactor;
}

float3 ComputePointLight(PointLightData light, float3 worldPosition, float3 surfaceNormal)
{
    float3 directionToLight = normalize(light.dynamicLightPosition - worldPosition);
    float diffuseFactor = max(dot(surfaceNormal, directionToLight), 0.0f);

    float distanceToLight = distance(light.dynamicLightPosition, worldPosition);
    float attenuation = 1.0f / (
        light.dynamicLightAttenuation_A +
        light.dynamicLightAttenuation_B * distanceToLight +
        light.dynamicLightAttenuation_C * pow(distanceToLight, 2)
    );

    float3 diffuseColor = diffuseFactor * attenuation * light.dynamicLightIntensity * light.dynamicLightColor;

    float3 specularColor = float3(0, 0, 0);
    if (light.specularEnabled == 1)
    {
        float3 directionToCamera = normalize(cameraPosition - worldPosition);
        float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
        specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity * attenuation;
    }

    return diffuseColor + specularColor;
}

float3 ComputeDirectionalLight(DirectionalLightData light, float3 worldPosition, float3 surfaceNormal)
{
    float3 directionToLight = normalize(-light.dynamicLightDirection);
    float diffuseFactor = max(dot(surfaceNormal, directionToLight), 0.0f);
    float3 diffuseColor = diffuseFactor * light.dynamicLightIntensity * light.dynamicLightColor;

    float3 specularColor = float3(0.0f, 0.0f, 0.0f);
    if (light.specularEnabled == 1)
    {
        float3 directionToCamera = normalize(cameraPosition - worldPosition);
        float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
        specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity;
    }

    return diffuseColor + specularColor;
}

float3 ComputeSpotLight(SpotLightData light, float3 worldPosition, float3 surfaceNormal)
{
    float3 directionToLight = normalize(light.dynamicLightPosition - worldPosition);
    float3 spotDirection = normalize(-light.dynamicLightDirection);

    float spotAlignment = dot(directionToLight, spotDirection);
    float innerCutoff = light.dynamicLightSpotCutoff;
    float outerCutoff = light.dynamicLightSpotCutoff - 0.1f;
    float spotEffect = smoothstep(outerCutoff, innerCutoff, spotAlignment);

    float diffuseFactor = max(dot(surfaceNormal, directionToLight), 0.0f);
    float distanceToLight = distance(light.dynamicLightPosition, worldPosition);

    float attenuation = 1.0f / (
        light.dynamicLightAttenuation_A +
        light.dynamicLightAttenuation_B * distanceToLight +
        light.dynamicLightAttenuation_C * pow(distanceToLight, 2)
    );

    float3 diffuseColor = diffuseFactor * attenuation * light.dynamicLightIntensity * light.dynamicLightColor * spotEffect;

    float3 specularColor = float3(0.0f, 0.0f, 0.0f);
    if (light.specularEnabled == 1)
    {
        float3 directionToCamera = normalize(cameraPosition - worldPosition);
        float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
        specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity * attenuation * spotEffect;
    }

    return diffuseColor + specularColor;
}

// float ComputeShadowFactor(float3 worldPos, float3 normal, float3 lightDir)
// {
//     float4 lightSpacePos = mul(float4(worldPos, 1.0f), lightViewProjBias);
//     lightSpacePos /= lightSpacePos.w;
//
//     float2 shadowUV = lightSpacePos.xy;
//     float shadowDepth = lightSpacePos.z;
//
//     if (shadowUV.x < 0.0f || shadowUV.x > 1.0f ||
//         shadowUV.y < 0.0f || shadowUV.y > 1.0f ||
//         shadowDepth < 0.0f || shadowDepth > 1.0f)
//         return 1.0f;
//
//     float cosTheta = saturate(dot(normal, normalize(-lightDir)));
//     float bias = shadowBias * tan(acos(cosTheta));
//     bias = clamp(bias, 0.0f, 0.01f);
//
//     float cmpDepth = shadowDepth - bias;
//     float shadow = shadowMap.SampleCmpLevelZero(shadowSampler, shadowUV, cmpDepth);
//     return shadow;
// }

// Mode 0: No PCF, No Comparison
float ComputeShadowFactor_Mode0(float3 worldPos, float3 normal, float3 lightDirection)
{
    float4 lightSpacePos = mul(float4(worldPos, 1.0f), lightViewProjBias);
    lightSpacePos /= lightSpacePos.w;

    float2 shadowUV = lightSpacePos.xy;
    float shadowDepth = lightSpacePos.z;

    if (shadowUV.x < 0.0f || shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f || shadowUV.y > 1.0f ||
        shadowDepth < 0.0f || shadowDepth > 1.0f)
        return 1.0f;

    float cosTheta = saturate(dot(normal, normalize(-lightDirection)));
    float bias = shadowBias * tan(acos(cosTheta));
    bias = clamp(bias, 0.0f, 0.01f);

    float storedDepth = shadowMap.SampleLevel(shadowSamplerRegular, shadowUV, 0).r;
    float currentDepth = shadowDepth - bias;

    return (currentDepth <= storedDepth) ? 1.0f : 0.0f;
}

// Mode 1: PCF, No Comparison
float ComputeShadowFactor_Mode1(float3 worldPos, float3 normal, float3 lightDirection)
{
    float4 lightSpacePos = mul(float4(worldPos, 1.0f), lightViewProjBias);
    lightSpacePos /= lightSpacePos.w;

    float2 shadowUV = lightSpacePos.xy;
    float shadowDepth = lightSpacePos.z;

    if (shadowUV.x < 0.0f || shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f || shadowUV.y > 1.0f ||
        shadowDepth < 0.0f || shadowDepth > 1.0f)
        return 1.0f;

    float cosTheta = saturate(dot(normal, normalize(-lightDirection)));
    float bias = shadowBias * tan(acos(cosTheta));
    bias = clamp(bias, 0.0f, 0.01f);

    float currentDepth = shadowDepth - bias;
    float shadow = 0.0f;
    float2 texelSize = 1.0f / float2(2048.0f, 2048.0f);

    for (int x = -1; x <= 1; ++x)
    {
        for (int y = -1; y <= 1; ++y)
        {
            float2 offset = float2(x, y) * texelSize;
            float storedDepth = shadowMap.SampleLevel(shadowSamplerRegular, shadowUV + offset, 0).r;
            shadow += (currentDepth <= storedDepth) ? 1.0f : 0.0f;
        }
    }
    return shadow / 9.0f;
}

// Mode 2: No PCF, Comparison (Hardware comparison sampler)
float ComputeShadowFactor_Mode2(float3 worldPos, float3 normal, float3 lightDirection)
{
    float4 lightSpacePos = mul(float4(worldPos, 1.0f), lightViewProjBias);
    lightSpacePos /= lightSpacePos.w;

    float2 shadowUV = lightSpacePos.xy;
    float shadowDepth = lightSpacePos.z;

    if (shadowUV.x < 0.0f || shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f || shadowUV.y > 1.0f ||
        shadowDepth < 0.0f || shadowDepth > 1.0f)
        return 1.0f;

    float cosTheta = saturate(dot(normal, normalize(-lightDirection)));
    float bias = shadowBias * tan(acos(cosTheta));
    bias = clamp(bias, 0.0f, 0.01f);

    float cmpDepth = shadowDepth - bias;
    return shadowMap.SampleCmpLevelZero(shadowSampler, shadowUV, cmpDepth);
}

// Mode 3: PCF, Comparison
float ComputeShadowFactor_Mode3(float3 worldPos, float3 normal, float3 lightDirection)
{
    float4 lightSpacePos = mul(float4(worldPos, 1.0f), lightViewProjBias);
    lightSpacePos /= lightSpacePos.w;

    float2 shadowUV = lightSpacePos.xy;
    float shadowDepth = lightSpacePos.z;

    if (shadowUV.x < 0.0f || shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f || shadowUV.y > 1.0f ||
        shadowDepth < 0.0f || shadowDepth > 1.0f)
        return 1.0f;

    float cosTheta = saturate(dot(normal, normalize(-lightDirection)));
    float bias = shadowBias * tan(acos(cosTheta));
    bias = clamp(bias, 0.0f, 0.01f);

    float cmpDepth = shadowDepth - bias;
    float shadow = 0.0f;
    float2 texelSize = 1.0f / float2(2048.0f, 2048.0f);

    for (int x = -1; x <= 1; ++x)
    {
        for (int y = -1; y <= 1; ++y)
        {
            float2 offset = float2(x, y) * texelSize;
            shadow += shadowMap.SampleCmpLevelZero(shadowSampler, shadowUV + offset, cmpDepth);
        }
    }
    return shadow / 9.0f;
}

float ComputeShadowFactor(float3 worldPos, float3 normal, float3 lightDirection)
{
    if (shadowMode == 0)
        return ComputeShadowFactor_Mode0(worldPos, normal, lightDirection);
    else if (shadowMode == 1)
        return ComputeShadowFactor_Mode1(worldPos, normal, lightDirection);
    else if (shadowMode == 2)
        return ComputeShadowFactor_Mode2(worldPos, normal, lightDirection);
    else // shadowMode == 3
        return ComputeShadowFactor_Mode3(worldPos, normal, lightDirection);
}


float4 main(PS_INPUT input) : SV_TARGET
{
    float3 normal = normalize(input.inNormal);
    float3 worldPos = input.inWorldPos;
    float3 pixelColor = objTexture.Sample(objSamplerState, input.inTexCoord);

    float3 ambientLight = ambientIntensity * ambientColor;
    float3 directLight = float3(0, 0, 0);
    float3 otherLights = float3(0, 0, 0);

    for (int i = 0; i < pointLightCount; ++i)
        otherLights += ComputePointLight(pointLights[i], worldPos, normal);

    for (int i = 0; i < spotLightCount; ++i)
        otherLights += ComputeSpotLight(spotLights[i], worldPos, normal);

    for (int i = 0; i < dirLightCount; ++i)
        directLight += ComputeDirectionalLight(dirLights[i], worldPos, normal);

    float3 shadowLightDir = lightDir;
    float shadowFactor = ComputeShadowFactor(worldPos, normal, shadowLightDir);

    float3 totalLight = ambientLight + otherLights + directLight * shadowFactor;

    float3 finalColor = pixelColor * totalLight;
    return float4(finalColor, 1.0f);
}