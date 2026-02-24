#pragma pack_matrix(column_major)

cbuffer Constants : register(b0)
{
    float4x4 projectionView;
    float4x4 worldMatrix;
    float4   materialColor;   // xyz = albedo color, w = hasTexture (1.0 = yes, 0.0 = no)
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
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // Standard transform
    float4 worldPos = mul(worldMatrix, float4(input.pos, 1.0f));
    output.pos = mul(projectionView, worldPos);

    output.normal = normalize(mul((float3x3)worldMatrix, input.normal));
    output.uv = input.uv;

    return output;
}
