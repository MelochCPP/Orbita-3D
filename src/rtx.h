#pragma once
// Direct3D 11 and NVIDIA Streamline 2.14.16. Only the Super Resolution plugin is used.
#include <cstdint>
#include <limits>
#include <string>
#include <windows.h>
#include <bcrypt.h>
#include <dxgi.h>
#include <d3d11.h>
#include <sl.h>
#include <sl_dlss.h>
#include "projection.h"
namespace orbit {
using std::wstring;
static_assert(sizeof(Vertex)==32 && sizeof(void*)==8 && sizeof(sl::BaseStructure)==32);
// Check offsets at the x64 ABI boundary used by the production DLLs.
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(sl::Preferences,renderAPI)==136);
static_assert(offsetof(sl::ResourceTag,extent)==48 && offsetof(sl::Resource,internalFlags)==104);
static_assert(offsetof(sl::Constants,motionVectorsJittered)==450);
static_assert(offsetof(sl::AdapterInfo,vkPhysicalDevice)==48);
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif
static_assert((int)sl::DLSSMode::eMaxQuality==3);
static_assert(SL_VERSION_MAJOR==2 && SL_VERSION_MINOR==14 && SL_VERSION_PATCH==16);
inline bool matchFile(const wstring &path,const char* digest){
 HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;
 bool ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0&&BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)==0;
 unsigned char bytes[32768],result[32];DWORD got=0;
 while(ok){
  if(!ReadFile(f,bytes,sizeof(bytes),&got,nullptr)){ok=false;break;}
  if(!got)break;
  ok=BCryptHashData(hash,bytes,got,0)==0;
 }
 if(ok)ok=BCryptFinishHash(hash,result,sizeof(result),0)==0;
 if(hash)BCryptDestroyHash(hash);
 if(alg)BCryptCloseAlgorithmProvider(alg,0);
 CloseHandle(f);
 constexpr char hex[]="0123456789abcdef";
 for(int i=0;i<32&&ok;i++)ok=digest[2*i]==hex[result[i]/16]&&digest[2*i+1]==hex[result[i]%16];
 return ok;
}
struct RTX{
 HMODULE dll=nullptr;
 bool initDone=false,supported=false,active=false;
 wstring path;const wchar_t *paths[1]{};
 sl::Feature feature=sl::kFeatureDLSS;
 sl::ViewportHandle view{0};
 sl::DLSSOptions opts{};
 sl::FrameToken *token=nullptr;
 U iw=0,ih=0,frame=0;float jx=0,jy=0;
 #define RTX_API(X) X(slInit) X(slShutdown) X(slIsFeatureSupported) X(slSetD3DDevice) X(slUpgradeInterface) X(slGetNewFrameToken) X(slSetTagForFrame) X(slEvaluateFeature) X(slSetConstants) X(slFreeResources) X(slGetFeatureFunction)
 #define RTX_PTR(N) PFun_##N *N=nullptr;
 RTX_API(RTX_PTR)
 RTX_PTR(slDLSSGetOptimalSettings) RTX_PTR(slDLSSSetOptions)
 #undef RTX_PTR
 void open(const wstring&dir,const wstring&data){
  path=dir+L"rtx";paths[0]=path.c_str();
  auto inter=path+L"\\sl.interposer.dll";
  // Accept only the unmodified production DLLs packaged with this build.
  if(!matchFile(inter,"b1d7395aebd7b9722841d64dcf7433680020b6a8e421f851c16d5ba0c2182edf")||
     !matchFile(path+L"\\sl.common.dll","38eea3b4209afc455636ea372b5933d65fcc13becec6c84d101dcfc4d8648f75")||
     !matchFile(path+L"\\sl.dlss.dll","18871eea87c90345da97d8109faa81ea7d5840e8d99b51b55b0e46cfa177f84e")||
     !matchFile(path+L"\\nvngx_dlss.dll","d00b5b0ab29c3ca101b70c3a5ecb3a01b7ef33766a3383a28a18623083e6123e"))return;
  dll=LoadLibraryExW(inter.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
  if(!dll)return;
  #define RTX_GET(N) N=reinterpret_cast<PFun_##N*>(GetProcAddress(dll,#N));if(!N)return;
  RTX_API(RTX_GET)
  #undef RTX_GET
  #undef RTX_API
  sl::Preferences p{};p.renderAPI=sl::RenderAPI::eD3D11;p.showConsole=false;
  p.flags=sl::PreferenceFlags::eDisableCLStateTracking|sl::PreferenceFlags::eUseManualHooking|sl::PreferenceFlags::eUseFrameBasedResourceTagging;
  p.engine=sl::EngineType::eCustom;p.engineVersion="1.0.0";p.projectId="f8ab4b92-931d-4ff6-9dea-3f2647ce12b2";
  p.featuresToLoad=&feature;p.numFeaturesToLoad=1;p.pathsToPlugins=paths;p.numPathsToPlugins=1;
  p.pathToLogsAndData=data.empty()?nullptr:data.c_str();
  initDone=slInit(p,sl::kSDKVersion)==sl::Result::eOk;
 }
 void attach(ID3D11Device*device,IDXGISwapChain*&chain){
  if(!initDone||slSetD3DDevice(device)!=sl::Result::eOk)return;
  void* proxy=chain;if(slUpgradeInterface(&proxy)!=sl::Result::eOk)return;
  chain=(IDXGISwapChain*)proxy;
  IDXGIDevice* dx=nullptr;IDXGIAdapter* card=nullptr;
  if(FAILED(device->QueryInterface(IID_PPV_ARGS(&dx))))return;
  HRESULT hr=dx->GetAdapter(&card);dx->Release();if(FAILED(hr))return;
  DXGI_ADAPTER_DESC desc{};hr=card->GetDesc(&desc);card->Release();if(FAILED(hr))return;
  sl::AdapterInfo a{};a.deviceLUID=(uint8_t*)&desc.AdapterLuid;a.deviceLUIDSizeInBytes=sizeof(LUID);
  if(slIsFeatureSupported(feature,a)!=sl::Result::eOk)return;
  void *q=nullptr,*set=nullptr;
  if(slGetFeatureFunction(feature,"slDLSSGetOptimalSettings",q)!=sl::Result::eOk||
     slGetFeatureFunction(feature,"slDLSSSetOptions",set)!=sl::Result::eOk||!q||!set)return;
  slDLSSGetOptimalSettings=(PFun_slDLSSGetOptimalSettings*)q;slDLSSSetOptions=(PFun_slDLSSSetOptions*)set;
  supported=true;
 }
 void off(){
  if(!active)return;
  opts.mode=sl::DLSSMode::eOff;slDLSSSetOptions(view,opts);slFreeResources(feature,view);
  active=false;token=nullptr;jx=jy=0;
 }
 void shutdown(){off();if(initDone)slShutdown();initDone=false;supported=false;}
 void close(){if(dll)FreeLibrary(dll);dll=nullptr;}
 bool enable(int mode,U width,U height){
  if(!supported||mode<1||mode>5)return false;
  using M=sl::DLSSMode;using P=sl::DLSSPreset;
  const M modes[]={M::eOff,M::eDLAA,M::eMaxQuality,M::eBalanced,M::eMaxPerformance,M::eUltraPerformance};
  opts.mode=modes[mode];opts.outputWidth=width;opts.outputHeight=height;
  opts.colorBuffersHDR=sl::eFalse;opts.useAutoExposure=sl::eTrue;opts.alphaUpscalingEnabled=sl::eFalse;
  opts.dlaaPreset=opts.qualityPreset=opts.balancedPreset=P::ePresetK;
  opts.performancePreset=P::ePresetM;opts.ultraPerformancePreset=P::ePresetL;
  sl::DLSSOptimalSettings settings{};
  if(slDLSSGetOptimalSettings(opts,settings)!=sl::Result::eOk)return false;
  iw=settings.optimalRenderWidth;ih=settings.optimalRenderHeight;
  if(!iw||!ih||iw>width||ih>height||slDLSSSetOptions(view,opts)!=sl::Result::eOk)return false;
  active=true;frame=0;return true;
 }
 static float halton(U i,U base){
  float t=1,f=0;
  while(i){t/=base;f+=t*(i%base);i/=base;}return f-.5f;
 }
 bool begin(const App&a){
  U n=frame%64+1;jx=halton(n,2);jy=halton(n,3);
  auto k=Reprojection::constants(a,jx,jy,!frame||a.cut);
  token=nullptr;frame++;
  return slGetNewFrameToken(token,nullptr)==sl::Result::eOk&&token&&slSetConstants(k,*token,view)==sl::Result::eOk;
 }
 bool evaluate(ID3D11DeviceContext *ctx,ID3D11Texture2D *rgb,ID3D11Texture2D *z,ID3D11Texture2D *vec,ID3D11Texture2D *out){
  using namespace sl;
  auto type=ResourceType::eTex2d;
  Resource c(type,rgb,0),d(type,z,0),v(type,vec,0),o(type,out,0);
  Extent input{0,0,iw,ih},output{0,0,opts.outputWidth,opts.outputHeight};
  auto life=ResourceLifecycle::eValidUntilPresent;
  ResourceTag tags[]={{&c,kBufferTypeScalingInputColor,life,&input},{&d,kBufferTypeDepth,life,&input},
                      {&v,kBufferTypeMotionVectors,life,&input},{&o,kBufferTypeScalingOutputColor,life,&output}};
  if(slSetTagForFrame(*token,view,tags,4,ctx)!=Result::eOk)return false;
  const BaseStructure *args[]={&view};
  return slEvaluateFeature(feature,*token,args,1,ctx)==Result::eOk;
 }
};
} // namespace orbit
