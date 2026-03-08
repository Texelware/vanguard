#pragma pack_matrix(column_major)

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

struct VS_INPUT
{
    float3 pos : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
};

struct VS_OUTPUT
{
    float4 pos : SV_POSITION;
    float3 worldPos : WORLD_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
    float4 lightSpacePos : LIGHT_SPACE_POS;
    float4 spotLightSpacePos : SPOT_LIGHT_SPACE_POS;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // Standard transform
    float4 worldPos = mul(worldMatrix, float4(input.pos, 1.0f));
    output.pos = mul(projectionView, worldPos);

    output.worldPos = worldPos.xyz;
    output.normal = normalize(mul((float3x3)worldMatrix, input.normal));
    output.uv = input.uv;

    // Shadow mapping: transform into light clip space
    output.lightSpacePos     = mul(lightViewProj, worldPos);
    output.spotLightSpacePos = mul(spotLightViewProj, worldPos);

    return output;
}
