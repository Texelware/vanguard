#pragma pack_matrix(column_major)

cbuffer Constants : register(b0)
{
    float4x4 projectionView;
    float4x4 worldMatrix;
    int      entityID;
    int      _pad0;
    int      _pad1;
    int      _pad2;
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

    float4 worldPos = mul(worldMatrix, float4(input.pos, 1.0f));
    output.pos = mul(projectionView, worldPos);

    output.normal = input.normal;
    output.uv = input.uv;

    return output;
}
