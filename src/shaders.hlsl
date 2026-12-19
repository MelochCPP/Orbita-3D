cbuffer View : register(b0) { float2 shiftNdc; float2 reserved; };
Texture2D atlas : register(t0);
SamplerState linearClamp : register(s0);
struct Input {
 float3 xyz : POSITION;
 float2 velocity : TEXCOORD0;
 float2 uv : TEXCOORD1;
 float4 color : COLOR0;
};
struct VertexOut {
 float4 position : SV_Position;
 float2 velocity : TEXCOORD0;
 float2 uv : TEXCOORD1;
 float4 color : COLOR0;
};
VertexOut VS(Input a){
 VertexOut b;
 b.position=float4(a.xyz.xy+shiftNdc,a.xyz.z,1);
 b.velocity=a.velocity; b.uv=a.uv; b.color=a.color;
 return b;
}
struct Outputs {
 float4 rgba : SV_Target0;
 float2 motion : SV_Target1;
};
Outputs PS(VertexOut f){
 Outputs o;
 float2 d=min(fwidth(f.uv)*.225,float2(1.7/2048.,1.7/1024.));
 float coverage;
 if(f.uv.x>.133 || f.uv.y>.251){
  float2 b=float2(d.x,-d.y);
  coverage=.25*(atlas.SampleLevel(linearClamp,f.uv+d,0).r+atlas.SampleLevel(linearClamp,f.uv-d,0).r+
                 atlas.SampleLevel(linearClamp,f.uv+b,0).r+atlas.SampleLevel(linearClamp,f.uv-b,0).r);
 }else coverage=atlas.SampleLevel(linearClamp,f.uv,0).r;
 o.rgba=float4(f.color.rgb, f.color.a*coverage);
 o.motion=f.velocity;
 return o;
}
float4 ScreenVS(uint id : SV_VertexID) : SV_Position {
 float2 p=float2((id<<1)&2,id&2);
 return float4(p*float2(2,-2)+float2(-1,1),0,1);
}
float4 ScreenPS(float4 p : SV_Position) : SV_Target0 {
 return float4(atlas.Load(int3(int2(p.xy),0)).rgb,1);
}
