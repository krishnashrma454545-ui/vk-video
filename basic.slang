struct VSInput {
  float2 inPoss;
  float3 inColor;
  float2 inTexCoord;
};

struct UnifromBuffer {
  float4x4 model;
  float4x4 view;
  float4x4 proj;
}

ConstantBuffer<UniformBuffer> ubo;

struct VSOutput
{
  float4 pos : SV_Position;
  float fragColor;
  float fragTexCoord;
};

[shader("vertex")]
VSOutput vertMain(VSInput input){
   VSOutput output;
   output.pos = mul(ubo.proj,mul(ubo.view,mul(ubo.model,float4(input.inPos,0.0,1.0))

   output.fragColor = input.inColor;
   output.fragColor = input.inTexCoord;
   return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertIn): SV_TARGET{
   return  float4(vertIn.fragTexCoord,0.0,1.0);
}
