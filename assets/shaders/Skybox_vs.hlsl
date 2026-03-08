cbuffer SkyboxConstants : register(b0)
{
    float4x4 viewProj;      // View-Projection (with translation stripped from view)
};

struct VS_INPUT
{
    float3 localPos : POSITION;
};

struct VS_OUTPUT
{
    float4 clipPos  : SV_POSITION;
    float3 localPos : LOCAL_POS;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // The cube vertex IS the sample direction — no need to transform to world
    output.localPos = input.localPos;

    // Multiply by a view-projection that has no translation (only rotation + projection)
    float4 pos = mul(viewProj, float4(input.localPos, 1.0f));

    // Trick: push to the far plane (z == w → NDC depth = 1.0)
    // so skybox is always behind everything
    output.clipPos = pos.xyww;

    return output;
}
