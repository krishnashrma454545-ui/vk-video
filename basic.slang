struct VSInput {
    [[vk::location(0)]] float3 inPosition;
    [[vk::location(1)]] float3 inColor;
    [[vk::location(2)]] float2 inTexCoord;
};

struct UniformBuffer {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
};
ConstantBuffer<UniformBuffer> ubo;

struct VSOutput
{
    float4 pos : SV_Position;
    float3 fragColor;
    float2 fragTexCoord;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;
    output.pos = mul(ubo.proj, mul(ubo.view, mul(ubo.model, float4(input.inPosition, 1.0))));
    output.fragColor = input.inColor;
    output.fragTexCoord = input.inTexCoord;
    return output;
}

[[vk::binding(1)]]
Sampler2D texY;      // Y plane  (R8_UNORM, full resolution)

[[vk::binding(2)]]
Sampler2D texUV;     // UV plane (R8G8_UNORM, half resolution)

[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_TARGET {
    float y = texY.Sample(vertIn.fragTexCoord).r;
    float u = texUV.Sample(vertIn.fragTexCoord).r;
    float v = texUV.Sample(vertIn.fragTexCoord).g;

    // BT.709 limited-range YUV -> RGB conversion
    float y_adj = 1.164384 * (y - 16.0 / 255.0);
    float u_adj = u - 128.0 / 255.0;
    float v_adj = v - 128.0 / 255.0;

    float r = y_adj + 1.792741 * v_adj;
    float g = y_adj - 0.213249 * u_adj - 0.532909 * v_adj;
    float b = y_adj + 2.112402 * u_adj;

    float3 rgb = saturate(float3(r, g, b));

    // Linearize: BT.709 output is gamma-encoded (≈sRGB), but the sRGB
    // framebuffer will apply linear->sRGB on write. Undo the gamma first
    // so the hardware re-applies it correctly (avoids double-gamma washout).
    rgb = pow(rgb, 2.2);

    return float4(rgb, 1.0) * float4(vertIn.fragColor, 1.0);
}
