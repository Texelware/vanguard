// IrradianceConvolution_cs.hlsl
// Convolves a cubemap to generate a diffuse irradiance map.
// Each texel integrates the hemisphere of incoming light weighted by cos(theta).

cbuffer Constants : register(b0)
{
    uint FaceIndex;
    uint OutputSize;    // Irradiance map face resolution (e.g. 32)
    uint _pad0;
    uint _pad1;
};

TextureCube<float4>  EnvironmentMap : register(t0);
SamplerState         LinearSampler : register(s0);
RWTexture2DArray<float4> IrradianceMap : register(u0);

static const float PI = 3.14159265359f;

// Convert cubemap face UV + face index to a 3D direction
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

[numthreads(8, 8, 1)]
void main(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= OutputSize || DTid.y >= OutputSize) return;
    
    float2 uv = (float2(DTid.xy) + 0.5f) / float(OutputSize);
    float3 normal = GetCubeDirection(FaceIndex, uv);
    
    // Build TBN from normal
    float3 up    = abs(normal.y) < 0.999f ? float3(0.0f, 1.0f, 0.0f) : float3(1.0f, 0.0f, 0.0f);
    float3 right = normalize(cross(up, normal));
    up = cross(normal, right);
    
    float3 irradiance = float3(0.0f, 0.0f, 0.0f);
    
    // Uniform hemisphere sampling
    float sampleDelta = 0.025f;
    float nrSamples = 0.0f;
    
    for (float phi = 0.0f; phi < 2.0f * PI; phi += sampleDelta)
    {
        for (float theta = 0.0f; theta < 0.5f * PI; theta += sampleDelta)
        {
            // Spherical to cartesian (in tangent space)
            float3 tangentSample = float3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
            
            // Tangent space to world
            float3 sampleVec = tangentSample.x * right + tangentSample.y * up + tangentSample.z * normal;
            
            irradiance += EnvironmentMap.SampleLevel(LinearSampler, sampleVec, 0).rgb * cos(theta) * sin(theta);
            nrSamples += 1.0f;
        }
    }
    
    irradiance = PI * irradiance / nrSamples;
    
    IrradianceMap[uint3(DTid.x, DTid.y, FaceIndex)] = float4(irradiance, 1.0f);
}
