#pragma pack_matrix(column_major)

cbuffer Constants : register(b0)
{
    float4x4 lightViewProj;
    float4x4 worldMatrix;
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
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    float4 worldPos = mul(worldMatrix, float4(input.pos, 1.0f));
    output.pos = mul(lightViewProj, worldPos);

    return output;
}
