cbuffer pixelBuffer : register(b0)
{
    float3 cameraPosition;
    float materialOpacity;

    float3 ambientColor;
    float ambientIntensity;

    float3 emissionColor;
    float emissionIntensity;

    float specularIntensity;
    float specularPower;
    int usePBR;
    int hasAlbedoMap;

    int hasNormalMap;
    int hasMetallicMap;
    int hasRoughnessMap;
    int hasAoMap;

    int hasEmissionMap;
};

// Point Light
struct PointLightData
{
    float3 dynamicLightColor;
    float  dynamicLightIntensity;

    float3 dynamicLightPosition;
    float  dynamicLightAttenuation_A;

    float  dynamicLightAttenuation_B;
    float  dynamicLightAttenuation_C;
    float2  padding1;
};

// Directional Light
struct DirectionalLightData
{
    float3 dynamicLightColor;
    float  dynamicLightIntensity;

    float3 dynamicLightDirection;
    float  padding1;
};

// Spot Light
struct SpotLightData
{
    float3 dynamicLightColor;
    float  dynamicLightIntensity;

    float3 dynamicLightPosition;
    float  dynamicLightAttenuation_A;

    float  dynamicLightAttenuation_B;
    float  dynamicLightAttenuation_C;
    float  dynamicLightSpotCutoff;
    float  padding1;

    float3 dynamicLightDirection;
    float  padding2;
};


cbuffer CB_Lights : register(b1)
{
    int pointLightCount;
    int dirLightCount;
    int spotLightCount;

    PointLightData pointLights[8];
    DirectionalLightData dirLights[1];
    SpotLightData spotLights[8];
};

cbuffer CB_Shadow : register(b2)
{
    float4x4 lightViewProj;
    float3 lightDir;
    float shadowBias;
    int shadowMode;
    float shadowMapWidth;
    float shadowMapHeight;
    float padding;
};

struct PS_INPUT
{
    float4 inPosition : SV_POSITION;
    float2 inTexCoord : TEXCOORD;
    float3 inNormal : NORMAL;
    float3 inWorldPos : WORLDPOSITION;
};

Texture2D diffuseMap : TEXTURE : register(t0);
Texture2D normalMap : TEXTURE : register(t1);
Texture2D metallicMap : TEXTURE : register(t2);
Texture2D roughnessMap : TEXTURE : register(t3);
Texture2D aoMap : TEXTURE : register(t4);
Texture2D emissionMap : TEXTURE : register(t5);
Texture2D shadowMap : TEXTURE : register(t6);

SamplerState objSamplerState : SAMPLER : register(s0);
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

    float3 directionToCamera = normalize(cameraPosition - worldPosition);
    float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
    specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity * attenuation;

    return diffuseColor + specularColor;
}

float3 ComputeDirectionalLight(DirectionalLightData light, float3 worldPosition, float3 surfaceNormal)
{
    float3 directionToLight = normalize(-light.dynamicLightDirection);
    float diffuseFactor = max(dot(surfaceNormal, directionToLight), 0.0f);
    float3 diffuseColor = diffuseFactor * light.dynamicLightIntensity * light.dynamicLightColor;

    float3 specularColor = float3(0.0f, 0.0f, 0.0f);
    float3 directionToCamera = normalize(cameraPosition - worldPosition);
    float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
    specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity;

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
    float3 directionToCamera = normalize(cameraPosition - worldPosition);
    float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
    specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity * attenuation * spotEffect;

    return diffuseColor + specularColor;
}

float ComputeShadowFactor(float3 worldPos, float3 normal)
{
    float4 lightSpacePos = mul(float4(worldPos, 1.0f), lightViewProj);
    lightSpacePos /= lightSpacePos.w;

    float4x4 biasMatrix = float4x4(
                 0.5f,  0.0f, 0.0f, 0.0f,
                 0.0f, -0.5f, 0.0f, 0.0f,
                 0.0f,  0.0f, 1.0f, 0.0f,
                 0.5f,  0.5f, 0.0f, 1.0f
             );
    lightSpacePos = mul(lightSpacePos, biasMatrix);

    float2 shadowUV = lightSpacePos.xy;
    float shadowDepth = lightSpacePos.z;

    if (shadowUV.x < 0.0f || shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f || shadowUV.y > 1.0f ||
        shadowDepth < 0.0f || shadowDepth > 1.0f)
    {
        return 1.0f;
    }


    float cosTheta = saturate(dot(normal, normalize(-lightDir)));
    float angleDependentBias = shadowBias * (1.0f - cosTheta);
    float distanceToLight = length(lightSpacePos.xyz);
    float finalBias = clamp(angleDependentBias + (distanceToLight * 0.0005f), 0.0f, 0.01f);

    bool usePCF = (shadowMode == 1 || shadowMode == 3);
    bool useComparison = (shadowMode == 2 || shadowMode == 3);

    float shadow = 0.0f;

    if (usePCF)
    {
        float2 texelSize = 1.0f / float2(shadowMapWidth, shadowMapHeight);
        for (int x = -1; x <= 1; ++x)
        {
            for (int y = -1; y <= 1; ++y)
            {
                float2 offset = float2(x, y) * texelSize;
                if (useComparison)
                {
                    // Mode 3
                    shadow += shadowMap.SampleCmpLevelZero(shadowSampler, shadowUV + offset, shadowDepth - finalBias);
                }
                else
                {
                    // Mode 1
                    float storedDepth = shadowMap.SampleLevel(shadowSamplerRegular, shadowUV + offset, 0).r;
                    shadow += (shadowDepth - finalBias <= storedDepth) ? 1.0f : 0.0f;
                }
            }
        }
        shadow /= 9.0f;
    }
    else
    {
        // No PCF
        if (useComparison)
        {
            // Mode 2
            shadow = shadowMap.SampleCmpLevelZero(shadowSampler, shadowUV, shadowDepth - finalBias);
        }
        else
        {
            // Mode 0
            float storedDepth = shadowMap.SampleLevel(shadowSamplerRegular, shadowUV, 0).r;
            shadow = (shadowDepth - finalBias <= storedDepth) ? 1.0f : 0.0f;
        }
    }
    return shadow;
}


float4 main(PS_INPUT input) : SV_TARGET
{
    float3 normal = normalize(input.inNormal);
    float3 worldPos = input.inWorldPos;

    float4 texColor = diffuseMap.Sample(objSamplerState, input.inTexCoord);
    float3 pixelColor = texColor.rgb;
    float pixelAlpha = texColor.a;

    float3 ambientLight = ambientIntensity * ambientColor;
    float3 directLight = float3(0, 0, 0);
    float3 otherLights = float3(0, 0, 0);

    for (int i = 0; i < pointLightCount; ++i)
        otherLights += ComputePointLight(pointLights[i], worldPos, normal);

    for (int i = 0; i < spotLightCount; ++i)
        otherLights += ComputeSpotLight(spotLights[i], worldPos, normal);

    for (int i = 0; i < dirLightCount; ++i)
        directLight += ComputeDirectionalLight(dirLights[i], worldPos, normal);

    float shadowFactor = ComputeShadowFactor(worldPos, normal);

    float3 totalLight = ambientLight + otherLights + directLight * shadowFactor;

    float3 finalColor = pixelColor * totalLight;
    float finalAlpha = pixelAlpha * materialOpacity;

    return float4(finalColor, finalAlpha);
}