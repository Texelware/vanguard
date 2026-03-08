#define MAX_LIGHTS 16

cbuffer Constants : register(b0)
{
    float4x4 projectionView;
    float4x4 worldMatrix;
    float4   materialColor;      // xyz = albedo color, w = hasTexture
    float4x4 lightViewProj;      // Directional light-space VP
    float4   shadowParams;       // x = bias, y = hasShadow, z/w = reserved
    float4x4 spotLightViewProj;  // Spot light-space VP
    float4   spotShadowParams;   // x = bias, y = hasSpotShadow, z = spotLightIndex, w = reserved
};

struct LightData
{
    float4 ColorIntensity;  // rgb = color, a = intensity
    float4 Position;        // xyz = world pos  (Point/Spot), w unused
    float4 Direction;       // xyz = world dir  (Dir/Spot),   w unused
    float4 Params;          // x = radius, y = innerAngleCos, z = outerAngleCos, w = type (0/1/2)
};

cbuffer LightBuffer : register(b1)
{
    LightData Lights[MAX_LIGHTS];
    int       ActiveLightCount;
    int       _pad0, _pad1, _pad2;
};

cbuffer SkylightBuffer : register(b2)
{
    float  skylightIntensity;
    float  hasSkylight;
    float  maxReflectionLod;
    float  _skyPad0;
    float3 skylightTint;
    float  _skyPad1;
};

Texture2D              albedoTexture : register(t0);
SamplerState           linearSampler : register(s0);

// Shadow map resources
Texture2D<float>       shadowMap       : register(t1);  // directional
Texture2D<float>       spotShadowMap   : register(t2);  // spot
SamplerComparisonState shadowSampler   : register(s1);

// IBL resources
TextureCube<float4>    irradianceMap    : register(t3);
TextureCube<float4>    prefilteredMap   : register(t4);
Texture2D<float2>      brdfLUT         : register(t5);
SamplerState           iblSampler      : register(s2);  // linear clamp

struct PS_INPUT
{
    float4 pos              : SV_POSITION;
    float3 worldPos         : WORLD_POSITION;
    float3 normal           : NORMAL;
    float2 uv               : TEXCOORD;
    float4 lightSpacePos    : LIGHT_SPACE_POS;
    float4 spotLightSpacePos: SPOT_LIGHT_SPACE_POS;
};

struct PS_OUTPUT
{
    float4 color : SV_Target0;
};

// ─── Attenuation helpers ─────────────────────────────
float DistanceAttenuation(float dist, float radius)
{
    float d2 = dist * dist;
    float r2 = radius * radius;
    float num = saturate(1.0f - (d2 / r2));
    return (num * num) / max(d2, 0.0001f);
}

// ─── Fresnel-Schlick approximation ───────────────────
float3 FresnelSchlickRoughness(float cosTheta, float3 F0, float roughness)
{
    return F0 + (max(float3(1.0f - roughness, 1.0f - roughness, 1.0f - roughness), F0) - F0) * pow(saturate(1.0f - cosTheta), 5.0f);
}

// ─── PCF shadow sampling (shared helper) ─────────────
float SampleShadowPCF(Texture2D<float> sMap, float4 lsPos, float bias, float3 N, float3 lightDir, bool isPerspective)
{
    if (isPerspective && lsPos.w <= 0.0f)
        return 1.0f;

    float3 projCoords = lsPos.xyz / lsPos.w;

    float2 shadowUV;
    shadowUV.x =  projCoords.x * 0.5f + 0.5f;
    shadowUV.y = -projCoords.y * 0.5f + 0.5f;
    float  currentDepth = projCoords.z;

    if (shadowUV.x < 0.0f || shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f || shadowUV.y > 1.0f ||
        currentDepth < 0.0f || currentDepth > 1.0f)
        return 1.0f;

    float NdotL = max(dot(N, -lightDir), 0.0f);
    float adjustedBias = max(bias * (1.0f - NdotL), bias * 0.5f);

    if (isPerspective)
        adjustedBias *= (1.0f + currentDepth * 2.0f);

    // 13-tap diamond PCF
    float shadow = 0.0f;
    float2 texelSize;
    sMap.GetDimensions(texelSize.x, texelSize.y);
    texelSize = 1.0f / texelSize;

    static const float2 offsets[13] = {
        float2( 0.0f,  0.0f),
        float2( 1.0f,  0.0f),
        float2(-1.0f,  0.0f),
        float2( 0.0f,  1.0f),
        float2( 0.0f, -1.0f),
        float2( 1.0f,  1.0f),
        float2(-1.0f,  1.0f),
        float2( 1.0f, -1.0f),
        float2(-1.0f, -1.0f),
        float2( 2.0f,  0.0f),
        float2(-2.0f,  0.0f),
        float2( 0.0f,  2.0f),
        float2( 0.0f, -2.0f)
    };

    [unroll]
    for (int i = 0; i < 13; i++)
    {
        float2 sampleUV = shadowUV + offsets[i] * texelSize;
        shadow += sMap.SampleCmpLevelZero(shadowSampler, sampleUV, currentDepth - adjustedBias);
    }
    shadow /= 13.0f;

    // Edge fade
    float fadeStart = 0.85f;
    float2 edgeDist = abs(shadowUV - 0.5f) * 2.0f;
    float edgeFade = 1.0f - saturate((max(edgeDist.x, edgeDist.y) - fadeStart) / (1.0f - fadeStart));
    shadow = lerp(1.0f, shadow, edgeFade);

    return shadow;
}

float CalculateShadow(float4 lightSpacePos, float3 N, float3 lightDir)
{
    if (shadowParams.y < 0.5f)
        return 1.0f;
    return SampleShadowPCF(shadowMap, lightSpacePos, shadowParams.x, N, lightDir, false);
}

float CalculateSpotShadow(float4 spotLSPos, float3 N, float3 lightDir)
{
    if (spotShadowParams.y < 0.5f)
        return 1.0f;
    return SampleShadowPCF(spotShadowMap, spotLSPos, spotShadowParams.x, N, lightDir, true);
}

PS_OUTPUT main(PS_INPUT input)
{
    PS_OUTPUT output;

    // --- Base Color ---
    float3 baseColor;
    if (materialColor.w > 0.5f)
        baseColor = albedoTexture.Sample(linearSampler, input.uv).rgb;
    else
        baseColor = materialColor.xyz;

    float3 N = normalize(input.normal);

    // =============================================
    // Dynamic Lighting
    // =============================================

    // --- Ambient / IBL ---
    float3 ambient = float3(0.0f, 0.0f, 0.0f);

    if (hasSkylight > 0.5f)
    {
        // --- Image-Based Lighting (IBL) ---
        float3 V = normalize(/*cameraPos - input.worldPos*/ float3(0,0,1)); // Use view direction
        // For now, approximate view direction from the worldMatrix
        // A proper camera position would be passed via cbuffer. Using normal as fallback.
        float3 R = reflect(-V, N);
        float NdotV = max(dot(N, V), 0.0f);

        // PBR parameters (default for non-PBR workflow)
        float metallic  = 0.0f;
        float roughness = 0.5f;

        float3 F0 = float3(0.04f, 0.04f, 0.04f);
        F0 = lerp(F0, baseColor, metallic);

        float3 F = FresnelSchlickRoughness(NdotV, F0, roughness);
        float3 kS = F;
        float3 kD = (1.0f - kS) * (1.0f - metallic);

        // Diffuse IBL (from irradiance map)
        float3 irradiance = irradianceMap.SampleLevel(iblSampler, N, 0).rgb;
        float3 diffuseIBL = kD * irradiance * baseColor;

        // Specular IBL (from prefiltered environment map + BRDF LUT)
        float3 prefilteredColor = prefilteredMap.SampleLevel(iblSampler, R, roughness * maxReflectionLod).rgb;
        float2 envBRDF = brdfLUT.SampleLevel(iblSampler, float2(NdotV, roughness), 0);
        float3 specularIBL = prefilteredColor * (F * envBRDF.x + envBRDF.y);

        ambient = (diffuseIBL + specularIBL) * skylightIntensity * skylightTint;
    }
    else
    {
        // Fallback hemisphere ambient (when no skylight)
        float3 skyColor    = float3(0.08f, 0.09f, 0.12f);
        float3 groundColor = float3(0.03f, 0.02f, 0.02f);
        float  hemiBlend   = N.y * 0.5f + 0.5f;
        ambient = lerp(groundColor, skyColor, hemiBlend) * baseColor;
    }

    float3 totalLight = ambient;

    // Spot shadow light index (passed from CPU)
    int spotShadowIdx = (int)spotShadowParams.z;

    // --- Iterate over all active dynamic lights ---
    for (int i = 0; i < ActiveLightCount; i++)
    {
        float3 lightColor     = Lights[i].ColorIntensity.rgb;
        float  lightIntensity = Lights[i].ColorIntensity.a;
        float  lightType      = Lights[i].Params.w;
        float  lightRadius    = Lights[i].Params.x;

        float3 contribution = float3(0.0f, 0.0f, 0.0f);

        if (lightType < 0.5f)
        {
            // ─── Directional Light ───
            float3 dir   = normalize(Lights[i].Direction.xyz);
            float  NdotL = max(dot(N, -dir), 0.0f);
            contribution = lightColor * NdotL * lightIntensity;

            if (i == 0)
            {
                float shadowFactor = CalculateShadow(input.lightSpacePos, N, dir);
                contribution *= shadowFactor;
            }
        }
        else if (lightType < 1.5f)
        {
            // ─── Point Light ───
            float3 lightPos = Lights[i].Position.xyz;
            float3 toLight  = lightPos - input.worldPos;
            float  dist     = length(toLight);
            float3 L        = toLight / max(dist, 0.0001f);

            float NdotL = max(dot(N, L), 0.0f);
            float atten = DistanceAttenuation(dist, lightRadius);
            contribution = lightColor * NdotL * atten * lightIntensity;
        }
        else
        {
            // ─── Spot Light ───
            float3 lightPos  = Lights[i].Position.xyz;
            float3 spotDir   = normalize(Lights[i].Direction.xyz);
            float  innerCos  = Lights[i].Params.y;
            float  outerCos  = Lights[i].Params.z;

            float3 toLight   = lightPos - input.worldPos;
            float  dist      = length(toLight);
            float3 L         = toLight / max(dist, 0.0001f);

            float NdotL = max(dot(N, L), 0.0f);
            float atten = DistanceAttenuation(dist, lightRadius);

            float cosAngle   = dot(-L, spotDir);
            float spotFactor = saturate((cosAngle - outerCos) / max(innerCos - outerCos, 0.0001f));

            contribution = lightColor * NdotL * atten * spotFactor * lightIntensity;

            if (i == spotShadowIdx)
            {
                float spotShadowFactor = CalculateSpotShadow(input.spotLightSpacePos, N, spotDir);
                contribution *= spotShadowFactor;
            }
        }

        totalLight += contribution * baseColor;
    }

    float3 finalColor = totalLight;

    // Subtle tone mapping (Reinhard)
    finalColor = finalColor / (finalColor + 0.1f);
    finalColor = pow(finalColor, 1.0f / 2.2f);

    output.color = float4(finalColor, 1.0f);

    return output;
}
