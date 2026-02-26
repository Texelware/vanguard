cbuffer Constants : register(b0)
{
    float4x4 projectionView;
    float4x4 worldMatrix;
    int      entityID;
    int      _pad0;
    int      _pad1;
    int      _pad2;
};

struct PS_INPUT
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
};

int main(PS_INPUT input) : SV_Target0
{
    return entityID;
}
