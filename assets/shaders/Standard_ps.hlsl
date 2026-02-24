cbuffer Constants : register(b0)
{
    float4x4 projectionView;
    float4x4 worldMatrix;
    float4   materialColor;   // xyz = albedo color, w = hasTexture (1.0 = yes, 0.0 = no)
};

Texture2D    albedoTexture : register(t0);
SamplerState linearSampler : register(s0);

struct PS_INPUT
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
};

struct PS_OUTPUT
{
    float4 color : SV_Target0;
};

PS_OUTPUT main(PS_INPUT input)
{
    PS_OUTPUT output;

    // --- Base Color ---
    float3 baseColor;
    if (materialColor.w > 0.5f)
        baseColor = albedoTexture.Sample(linearSampler, input.uv).rgb;
    else
        baseColor = materialColor.xyz;

    float3 N = normalize(input.normal);

    // =============================================
    // 3-Point Lighting + Hemisphere Ambient
    // =============================================

    // --- Hemisphere ambient (very subtle, just enough to not be pure black) ---
    float3 skyColor    = float3(0.08f, 0.09f, 0.12f);
    float3 groundColor = float3(0.03f, 0.02f, 0.02f);
    float  hemiBlend   = N.y * 0.5f + 0.5f;
    float3 ambient     = lerp(groundColor, skyColor, hemiBlend);

    // --- Key Light (upper-front-right, sharp N·L for clear shadows) ---
    float3 keyDir   = normalize(float3(0.3f, -0.7f, -0.6f));
    float3 keyColor = float3(1.0f, 0.95f, 0.9f);
    float  keyNdotL = max(dot(N, -keyDir), 0.0f);
    float3 key      = keyColor * keyNdotL * 0.6f;

    // --- Fill Light (left-front, much dimmer than key) ---
    float3 fillDir   = normalize(float3(-0.5f, -0.3f, -0.4f));
    float3 fillColor = float3(0.4f, 0.45f, 0.6f);
    float  fillNdotL = max(dot(N, -fillDir), 0.0f);
    float3 fill      = fillColor * fillNdotL * 0.12f;

    // --- Rim Light (behind model, subtle edge highlight) ---
    float3 rimDir   = normalize(float3(0.0f, -0.2f, 0.8f));
    float3 rimColor = float3(0.5f, 0.55f, 0.65f);
    float  rimDot   = 1.0f - max(dot(N, float3(0.0f, 0.0f, -1.0f)), 0.0f);
    float  rimPow   = pow(rimDot, 3.0f);
    float  rimLight = max(dot(N, -rimDir), 0.0f);
    float3 rim      = rimColor * rimPow * rimLight * 0.2f;

    // --- Combine ---
    float3 totalLight = ambient + key + fill + rim;
    float3 finalColor = baseColor * totalLight;

    // Subtle tone mapping to avoid harsh clipping
    finalColor = finalColor / (finalColor + 0.1f);     // soft compress
    finalColor = pow(finalColor, 1.0f / 2.2f);         // gamma correction (linear → sRGB)

    output.color = float4(finalColor, 1.0f);

    return output;
}
