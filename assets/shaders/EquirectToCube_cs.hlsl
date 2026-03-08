// EquirectToCube_cs.hlsl
// Converts an equirectangular HDR environment map into a cubemap.
// Dispatched once per face: 6 dispatches total, face index passed via constant buffer.

cbuffer Constants : register(b0)
{
    uint FaceIndex;    // 0-5: +X, -X, +Y, -Y, +Z, -Z
    uint CubeSize;     // Output cubemap face resolution
    uint _pad0;
    uint _pad1;
};

Texture2D<float4>   EquirectMap : register(t0);
SamplerState        LinearSampler : register(s0);
RWTexture2DArray<float4> CubeMap : register(u0);

// Convert cubemap face UV + face index to a 3D direction
float3 GetCubeDirection(uint face, float2 uv)
{
    // Map [0,1] to [-1,1]
    float2 st = uv * 2.0f - 1.0f;
    
    float3 dir;
    switch (face)
    {
        case 0: dir = float3( 1.0f, -st.y, -st.x); break; // +X
        case 1: dir = float3(-1.0f, -st.y,  st.x); break; // -X
        case 2: dir = float3( st.x,  1.0f,  st.y); break; // +Y
        case 3: dir = float3( st.x, -1.0f, -st.y); break; // -Y
        case 4: dir = float3( st.x, -st.y,  1.0f); break; // +Z
        case 5: dir = float3(-st.x, -st.y, -1.0f); break; // -Z
        default: dir = float3(0, 0, 1); break;
    }
    return normalize(dir);
}

// Sample equirectangular map from a 3D direction
float4 SampleEquirectangular(float3 dir)
{
    static const float PI = 3.14159265359f;
    
    // Spherical coordinates
    float phi   = atan2(dir.z, dir.x);      // [-PI, PI]
    float theta = asin(clamp(dir.y, -1.0f, 1.0f)); // [-PI/2, PI/2]
    
    float2 uv;
    uv.x = phi   / (2.0f * PI) + 0.5f;     // [0, 1]
    uv.y = theta / PI + 0.5f;               // [0, 1]
    
    return EquirectMap.SampleLevel(LinearSampler, uv, 0);
}

[numthreads(16, 16, 1)]
void main(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= CubeSize || DTid.y >= CubeSize) return;
    
    float2 uv = (float2(DTid.xy) + 0.5f) / float(CubeSize);
    float3 dir = GetCubeDirection(FaceIndex, uv);
    
    float4 color = SampleEquirectangular(dir);
    
    CubeMap[uint3(DTid.x, DTid.y, FaceIndex)] = color;
}
