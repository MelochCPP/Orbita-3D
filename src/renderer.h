#pragma once
#include "rtx.h"
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <stdexcept>
#include <cstdio>
namespace orbit {
using Microsoft::WRL::ComPtr;
inline void check(HRESULT hr,const char*stage){
 if(FAILED(hr)){
  char msg[256];snprintf(msg,sizeof msg,"%s (HRESULT 0x%08lx)",stage,(unsigned long)hr);
  throw std::runtime_error(msg);
 }
}
struct Data{
 const void*bytes;DWORD count;
 Data(int id){
  HMODULE self=GetModuleHandleW(nullptr);HRSRC r=FindResourceW(self,MAKEINTRESOURCEW(id),RT_RCDATA);
  if(!r)throw std::runtime_error("Resource missing");
  count=SizeofResource(self,r);bytes=LockResource(LoadResource(self,r));
  if(!bytes||!count)throw std::runtime_error("Empty data");
 }
};
constexpr DXGI_FORMAT rgb8=DXGI_FORMAT_R8G8B8A8_UNORM;
struct Target{
 ComPtr<ID3D11Texture2D> tex;
 ComPtr<ID3D11RenderTargetView> rtv;
 ComPtr<ID3D11DepthStencilView> dsv;
 ComPtr<ID3D11ShaderResourceView> srv;
 void create(ID3D11Device* dev,UINT w,UINT h,DXGI_FORMAT fmt,UINT bind,UINT samples=1,const void* initial=nullptr){
  D3D11_TEXTURE2D_DESC d{};d.Width=w;d.Height=h;d.MipLevels=1;d.ArraySize=1;d.Format=fmt;
  d.SampleDesc.Count=samples;d.Usage=initial?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DEFAULT;d.BindFlags=bind;
  D3D11_SUBRESOURCE_DATA bytes{initial,w,0};
  check(dev->CreateTexture2D(&d,initial?&bytes:nullptr,tex.ReleaseAndGetAddressOf()),"Texture2D");
  if(bind&D3D11_BIND_RENDER_TARGET)check(dev->CreateRenderTargetView(tex.Get(),nullptr,rtv.ReleaseAndGetAddressOf()),"RenderTargetView");
  if(bind&D3D11_BIND_DEPTH_STENCIL){
   D3D11_DEPTH_STENCIL_VIEW_DESC zs{};zs.Format=DXGI_FORMAT_D32_FLOAT;
   zs.ViewDimension=samples>1?D3D11_DSV_DIMENSION_TEXTURE2DMS:D3D11_DSV_DIMENSION_TEXTURE2D;
   check(dev->CreateDepthStencilView(tex.Get(),&zs,dsv.ReleaseAndGetAddressOf()),"Depth view");
  }
  if(bind&D3D11_BIND_SHADER_RESOURCE){
   D3D11_SHADER_RESOURCE_VIEW_DESC s{};s.Format=fmt==DXGI_FORMAT_R32_TYPELESS?DXGI_FORMAT_R32_FLOAT:fmt;
   s.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;s.Texture2D.MipLevels=1;
   check(dev->CreateShaderResourceView(tex.Get(),&s,srv.ReleaseAndGetAddressOf()),"Texture view");
  }
 }
};
struct Renderer {
 RTX sl;
 ComPtr<ID3D11Device> dev;
 ComPtr<ID3D11DeviceContext> ctx;
 ComPtr<IDXGISwapChain> swap;
 ComPtr<ID3D11Texture2D> back;
 ComPtr<ID3D11VertexShader> vs,copyVS;
 ComPtr<ID3D11PixelShader> ps,copyPS;
 ComPtr<ID3D11InputLayout> layout;
 ComPtr<ID3D11Buffer> vb,cb;
 ComPtr<ID3D11RasterizerState> raster;
 ComPtr<ID3D11BlendState> blend;
 ComPtr<ID3D11DepthStencilState> test,flat;
 ComPtr<ID3D11SamplerState> filter;
 Target atlas,screen,depth,input,zbuffer,motion,result;
 UINT W=0,Ht=0,msaa=1;int mode=0;
 ComPtr<ID3DBlob> compile(Data data,const char* name,const char* profile){
  ComPtr<ID3DBlob> blob,errors;
  HRESULT hr=D3DCompile(data.bytes,data.count,"shaders.hlsl",nullptr,nullptr,name,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&blob,&errors);
  if(FAILED(hr)&&errors)throw std::runtime_error((const char*)errors->GetBufferPointer());
  check(hr,name);return blob;
 }
 void pipeline(){
  Data src(102);
  auto a=compile(src,"VS","vs_5_0"),b=compile(src,"PS","ps_5_0"),c=compile(src,"ScreenVS","vs_5_0"),d=compile(src,"ScreenPS","ps_5_0");
  check(dev->CreateVertexShader(a->GetBufferPointer(),a->GetBufferSize(),nullptr,&vs),"VS");
  check(dev->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&ps),"PS");
  check(dev->CreateVertexShader(c->GetBufferPointer(),c->GetBufferSize(),nullptr,&copyVS),"ScreenVS");
  check(dev->CreatePixelShader(d->GetBufferPointer(),d->GetBufferSize(),nullptr,&copyPS),"ScreenPS");
  D3D11_INPUT_ELEMENT_DESC format[]={
   {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
   {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
   {"TEXCOORD",1,DXGI_FORMAT_R32G32_FLOAT,0,20,D3D11_INPUT_PER_VERTEX_DATA,0},
   {"COLOR",0,rgb8,0,28,D3D11_INPUT_PER_VERTEX_DATA,0}};
  check(dev->CreateInputLayout(format,4,a->GetBufferPointer(),a->GetBufferSize(),&layout),"Vertex layout");
  D3D11_BUFFER_DESC bd{};bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;bd.ByteWidth=capacity*sizeof(Vertex);
  bd.Usage=D3D11_USAGE_DYNAMIC;bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
  check(dev->CreateBuffer(&bd,nullptr,&vb),"VB");
  bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;bd.ByteWidth=16;bd.Usage=D3D11_USAGE_DEFAULT;bd.CPUAccessFlags=0;
  check(dev->CreateBuffer(&bd,nullptr,&cb),"Constants");
  D3D11_RASTERIZER_DESC rs{};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;
  rs.DepthClipEnable=TRUE;rs.MultisampleEnable=TRUE;check(dev->CreateRasterizerState(&rs,&raster),"Rasterizer");
  D3D11_BLEND_DESC bs{};bs.IndependentBlendEnable=TRUE;
  auto &srcBlend=bs.RenderTarget[0];srcBlend.BlendEnable=TRUE;
  srcBlend.SrcBlend=D3D11_BLEND_SRC_ALPHA;srcBlend.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;srcBlend.BlendOp=D3D11_BLEND_OP_ADD;
  srcBlend.SrcBlendAlpha=D3D11_BLEND_ONE;srcBlend.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;srcBlend.BlendOpAlpha=D3D11_BLEND_OP_ADD;
  srcBlend.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
  for(int i=1;i<8;i++){bs.RenderTarget[i]=srcBlend;bs.RenderTarget[i].BlendEnable=FALSE;}
  check(dev->CreateBlendState(&bs,&blend),"Blend state");
  D3D11_DEPTH_STENCIL_DESC depthDesc{};depthDesc.DepthEnable=TRUE;depthDesc.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;depthDesc.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
  depthDesc.StencilReadMask=depthDesc.StencilWriteMask=255;
  depthDesc.FrontFace={D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_COMPARISON_ALWAYS};depthDesc.BackFace=depthDesc.FrontFace;
  check(dev->CreateDepthStencilState(&depthDesc,&test),"Depth state");depthDesc.DepthEnable=FALSE;depthDesc.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
  check(dev->CreateDepthStencilState(&depthDesc,&flat),"Flat state");
  Data characters(101);
  if(characters.count!=2048*1024)throw std::runtime_error("Invalid atlas");
  atlas.create(dev.Get(),2048,1024,DXGI_FORMAT_R8_UNORM,D3D11_BIND_SHADER_RESOURCE,1,characters.bytes);
  D3D11_SAMPLER_DESC ss{};ss.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;ss.AddressU=ss.AddressV=ss.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
  ss.MaxAnisotropy=1;ss.ComparisonFunc=D3D11_COMPARISON_NEVER;ss.MaxLOD=0;
  check(dev->CreateSamplerState(&ss,&filter),"Sampler");
 }
 void initialize(HWND hwnd,const wstring &dir,const wstring&data,Game&g,bool noRTX){
  if(!noRTX)sl.open(dir,data);
  DXGI_SWAP_CHAIN_DESC sd{};sd.BufferDesc.Format=rgb8;sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.BufferCount=2;sd.OutputWindow=hwnd;sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
  auto create=[&](D3D_DRIVER_TYPE type){
   D3D_FEATURE_LEVEL feature=D3D_FEATURE_LEVEL_11_0;
   return D3D11CreateDeviceAndSwapChain(nullptr,type,nullptr,0,&feature,1,D3D11_SDK_VERSION,&sd,swap.ReleaseAndGetAddressOf(),dev.ReleaseAndGetAddressOf(),nullptr,ctx.ReleaseAndGetAddressOf());
  };
  if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE))){
   sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
   if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE)))check(create(D3D_DRIVER_TYPE_WARP),"Direct3D 11");
  }
  auto sc=swap.Detach();sl.attach(dev.Get(),sc);swap.Attach(sc);
  g.support=sl.supported?1:-1;if(!sl.supported)g.dlss=0;
  ComPtr<IDXGIFactory> factory;
  if(SUCCEEDED(swap->GetParent(IID_PPV_ARGS(&factory))))factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
  UINT qa=0,qb=0;
  if(SUCCEEDED(dev->CheckMultisampleQualityLevels(rgb8,4,&qa))&&SUCCEEDED(dev->CheckMultisampleQualityLevels(DXGI_FORMAT_D32_FLOAT,4,&qb))&&qa&&qb)msaa=4;
  pipeline();
 }
 void sync(){
  ctx->ClearState();ctx->Flush();
  if(!sl.active)return;
  D3D11_QUERY_DESC q={D3D11_QUERY_EVENT,0};ComPtr<ID3D11Query> fence;
  if(SUCCEEDED(dev->CreateQuery(&q,&fence))){
   ctx->End(fence.Get());ctx->Flush();
   while(ctx->GetData(fence.Get(),nullptr,0,0)==S_FALSE)Sleep(1);
  }
 }
 void releaseDLSS(){
  sl.off();input={};zbuffer={};motion={};result={};mode=0;
 }
 void failDLSS(Game&g){
  sync();releaseDLSS();g.dlss=0;g.support=-2;
 }
 void resize(UINT w,UINT h,App&a){
  if(W==w&&Ht==h&&mode==a.g.dlss)return;
  sync();releaseDLSS();a.newCamera=true;
  a.g.outW=a.g.renderW=w;a.g.outH=a.g.renderH=h;
  if(W!=w||Ht!=h){
   back.Reset();screen={};depth={};
   check(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"ResizeBuffers");
   check(swap->GetBuffer(0,IID_PPV_ARGS(&back)),"GetBuffer");
   W=w;Ht=h;
   screen.create(dev.Get(),w,h,rgb8,D3D11_BIND_RENDER_TARGET,msaa);
   depth.create(dev.Get(),w,h,DXGI_FORMAT_D32_FLOAT,D3D11_BIND_DEPTH_STENCIL,msaa);
  }
  if(a.g.dlss){
   if(!sl.enable(a.g.dlss,w,h)){failDLSS(a.g);return;}
   try{
    UINT flags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
    input.create(dev.Get(),sl.iw,sl.ih,rgb8,flags);
    zbuffer.create(dev.Get(),sl.iw,sl.ih,DXGI_FORMAT_R32_TYPELESS,D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_DEPTH_STENCIL);
    motion.create(dev.Get(),sl.iw,sl.ih,DXGI_FORMAT_R16G16_FLOAT,flags);
    result.create(dev.Get(),w,h,rgb8,D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS|D3D11_BIND_RENDER_TARGET);
    mode=a.g.dlss;a.g.renderW=sl.iw;a.g.renderH=sl.ih;
   }catch(const std::exception&){failDLSS(a.g);}
  }
 }
 void bind(bool upscale){
  auto w=upscale?sl.iw:W,h=upscale?sl.ih:Ht;
  D3D11_VIEWPORT vp{0,0,(float)w,(float)h,0,1};
  ctx->RSSetState(raster.Get());ctx->RSSetViewports(1,&vp);
  ID3D11RenderTargetView *rt[]={upscale?input.rtv.Get():screen.rtv.Get(),upscale?motion.rtv.Get():nullptr};
  auto *ds=upscale?zbuffer.dsv.Get():depth.dsv.Get();
  ctx->OMSetRenderTargets(upscale?2:1,rt,ds);ctx->OMSetBlendState(blend.Get(),nullptr,0xffffffff);
  UINT stride=sizeof(Vertex),zero=0;
  ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  ctx->IASetInputLayout(layout.Get());ctx->IASetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&zero);
  float constants[4]={upscale?2*sl.jx/w:0,upscale?-2*sl.jy/h:0,0,0};
  ctx->UpdateSubresource(cb.Get(),0,nullptr,constants,0,0);
  ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
  ctx->PSSetShaderResources(0,1,atlas.srv.GetAddressOf());ctx->PSSetSamplers(0,1,filter.GetAddressOf());
 }
 void draw(const App&a,int i,ID3D11DepthStencilView *z=nullptr){
  if(z)ctx->ClearDepthStencilView(z,D3D11_CLEAR_DEPTH,1,0);
  ctx->OMSetDepthStencilState(z?test.Get():flat.Get(),0);
  int first=i?a.ends[i-1]:0;
  if(a.ends[i]>first)ctx->Draw(a.ends[i]-first,first);
 }
 void world(const App&a,bool up){
  bind(up);float black[4]={};
  ctx->ClearRenderTargetView(up?input.rtv.Get():screen.rtv.Get(),black);
  if(up)ctx->ClearRenderTargetView(motion.rtv.Get(),black);
  draw(a,0);draw(a,1,up?zbuffer.dsv.Get():depth.dsv.Get());draw(a,2);
 }
 void paint(App&a){
  D3D11_MAPPED_SUBRESOURCE mapped{};check(ctx->Map(vb.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"Map");
  memcpy(mapped.pData,a.mesh,a.nv*sizeof(Vertex));ctx->Unmap(vb.Get(),0);
  bool ok=false;
  if(mode&&sl.begin(a)){
   world(a,true);
   ctx->ClearState();
   ok=sl.evaluate(ctx.Get(),input.tex.Get(),zbuffer.tex.Get(),motion.tex.Get(),result.tex.Get());
   ctx->ClearState();
  }
  if(ok){
   bind(false);
   ctx->OMSetDepthStencilState(flat.Get(),0);ctx->IASetInputLayout(nullptr);
   ctx->VSSetShader(copyVS.Get(),nullptr,0);ctx->PSSetShader(copyPS.Get(),nullptr,0);
   ctx->PSSetShaderResources(0,1,result.srv.GetAddressOf());ctx->Draw(3,0);
   bind(false);
  }else{
   if(mode)failDLSS(a.g);
   world(a,false);
  }
  // Interface and next-piece view always use the physical output resolution.
  draw(a,3);draw(a,4,depth.dsv.Get());draw(a,5);
  ctx->OMSetRenderTargets(0,nullptr,nullptr);
  if(msaa>1)ctx->ResolveSubresource(back.Get(),0,screen.tex.Get(),0,rgb8);
  else ctx->CopyResource(back.Get(),screen.tex.Get());
  HRESULT hr=swap->Present(1,0);if(hr==DXGI_STATUS_OCCLUDED)Sleep(70);
  check(hr,"Present");
 }
 void finish(){
  if(ctx){sync();releaseDLSS();}
  sl.shutdown();back.Reset();swap.Reset();ctx.Reset();dev.Reset();sl.close();
 }
};
}
