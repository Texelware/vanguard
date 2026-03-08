TextureCube<float4> envMap    : register(t0);
SamplerState        iblSampler : register(s0);

cbuffer SkyboxParams : register(b1)
{
    float intensity;
    float exposure;   // 2^exposure applied to HDR output
    float2 _pad;
};

struct PS_INPUT
{
    float4 clipPos  : SV_POSITION;
    float3 localPos : LOCAL_POS;
};

float4 main(PS_INPUT input) : SV_Target0
{
    // localPos is the direction into the cubemap
    float3 dir = normalize(input.localPos);

    // Sample the environment map (highest mip = unfiltered raw HDR)
    float3 color = envMap.SampleLevel(iblSampler, dir, 0.0f).rgb;

    // Apply intensity and exposure tonemapping
    color *= intensity * pow(2.0f, exposure);

    // Simple Reinhard tonemapping + gamma correction
    color = color / (color + 1.0f);
    color = pow(color, 1.0f / 2.2f);

    return float4(color, 1.0f);
}
