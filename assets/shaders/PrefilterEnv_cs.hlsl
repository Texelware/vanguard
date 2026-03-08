// PrefilterEnv_cs.hlsl
// Pre-filters environment cubemap for specular IBL at varying roughness levels.
// Each mip level corresponds to a different roughness value.
// Uses importance-sampled GGX distribution.

cbuffer Constants : register(b0)
{
    uint  FaceIndex;
    uint  OutputSize;     // Current mip level face resolution
    float Roughness;      // 0.0 to 1.0 for the current mip level
    uint  _pad0;
};

TextureCube<float4>  EnvironmentMap : register(t0);
SamplerState         LinearSampler : register(s0);
RWTexture2DArray<float4> PrefilteredMap : register(u0);

static const float PI = 3.14159265359f;

float3 GetCubeDirection(uint face, float2 uv)
{
    float2 st = uv * 2.0f - 1.0f;
    
    float3 dir;
    switch (face)
    {
        case 0: dir = float3( 1.0f, -st.y, -st.x); break;
        case 1: dir = float3(-1.0f, -st.y,  st.x); break;
        case 2: dir = float3( st.x,  1.0f,  st.y); break;
        case 3: dir = float3( st.x, -1.0f, -st.y); break;
        case 4: dir = float3( st.x, -st.y,  1.0f); break;
        case 5: dir = float3(-st.x, -st.y, -1.0f); break;
        default: dir = float3(0, 0, 1); break;
    }
    return normalize(dir);
}

// Radical inverse using Van der Corput sequence
float RadicalInverse_VdC(uint bits)
{
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10; // / 0x100000000
}

float2 Hammersley(uint i, uint N)
{
    return float2(float(i) / float(N), RadicalInverse_VdC(i));
}

// GGX importance sampling
float3 ImportanceSampleGGX(float2 Xi, float3 N, float roughness)
{
    float a = roughness * roughness;
    
    float phi   = 2.0f * PI * Xi.x;
    float cosTheta = sqrt((1.0f - Xi.y) / (1.0f + (a * a - 1.0f) * Xi.y));
    float sinTheta = sqrt(1.0f - cosTheta * cosTheta);
    
    // Spherical to cartesian
    float3 H;
    H.x = cos(phi) * sinTheta;
    H.y = sin(phi) * sinTheta;
    H.z = cosTheta;
    
    // TBN
    float3 up    = abs(N.y) < 0.999f ? float3(0.0f, 1.0f, 0.0f) : float3(1.0f, 0.0f, 0.0f);
    float3 right = normalize(cross(up, N));
    up = cross(N, right);
    
    float3 sampleVec = right * H.x + up * H.y + N * H.z;
    return normalize(sampleVec);
}

[numthreads(8, 8, 1)]
void main(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= OutputSize || DTid.y >= OutputSize) return;
    
    float2 uv = (float2(DTid.xy) + 0.5f) / float(OutputSize);
    float3 N = GetCubeDirection(FaceIndex, uv);
    float3 R = N;
    float3 V = R;
    
    const uint SAMPLE_COUNT = 1024u;
    float totalWeight = 0.0f;
    float3 prefilteredColor = float3(0.0f, 0.0f, 0.0f);
    
    for (uint i = 0u; i < SAMPLE_COUNT; ++i)
    {
        float2 Xi = Hammersley(i, SAMPLE_COUNT);
        float3 H  = ImportanceSampleGGX(Xi, N, Roughness);
        float3 L  = normalize(2.0f * dot(V, H) * H - V);
        
        float NdotL = max(dot(N, L), 0.0f);
        if (NdotL > 0.0f)
        {
            prefilteredColor += EnvironmentMap.SampleLevel(LinearSampler, L, 0).rgb * NdotL;
            totalWeight += NdotL;
        }
    }
    
    prefilteredColor /= max(totalWeight, 0.001f);
    
    PrefilteredMap[uint3(DTid.x, DTid.y, FaceIndex)] = float4(prefilteredColor, 1.0f);
}
