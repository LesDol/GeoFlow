#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_sdlgpu3.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <string>
#include <cstdio>
using std::clamp;
struct V {
 float x,y,z;
 V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
 V operator*(float f)const{return {x*f,y*f,z*f};}
 V unit()const{return *this*(1.f/sqrtf(x*x+y*y+z*z));}
};
struct Quad {float x,y,z,w;};
struct Scene {Quad eye,forward,right,up,settings;};
constexpr int N=513;
std::vector<Quad> land(N*N);
int seed=17;
float sea=24,relief=1,sun=.68f,fog=.64f,speed=110;
V eye{55,235,-850};
float yaw=-.06f,pitch=-.19f;
bool lines=false,ui=true,look=false;
float hash(int x,int y){
 unsigned h=x*374761393u+y*668265263u+seed*179423u;
 h=(h^(h>>13))*1274126177u;
 return ((h^(h>>16))&65535)/32768.f-1;
}
float noise(float x,float y){
 int i=int(floorf(x)),j=int(floorf(y));
 x-=i;y-=j;x=x*x*(3-2*x);y=y*y*(3-2*y);
 return std::lerp(std::lerp(hash(i,j),hash(i+1,j),x),std::lerp(hash(i,j+1),hash(i+1,j+1),x),y);
}
float terrain(float x,float z){
 float d=x-230*sinf(z*.004f)-noise(x*.002f,z*.002f)*140;
 float basin=sqrtf(d*d+z*z*.15f);
 float edge=clamp((basin-200)/840,0.f,1.f);
 float n=0,amp=1;
 float u=x*.0026f,v=z*.0026f;
 for(int k=0;k<6;k++){
  n+=amp*(.48f-fabsf(noise(u,v)));
  float next=u*1.65f-v*1.18f;v=v*1.65f+u*1.18f;u=next;amp*=.49f;
 }
 return relief*(-74+edge*460+n*(65+edge*300)+noise(x*.0014f,z*.0014f)*95+std::max(0.f,z-850)*.29f);
}
float at(int x,int z){return land[clamp(z,0,512)*N+clamp(x,0,512)].x;}
void generate(){
 for(int z=0;z<N;z++)for(int x=0;x<N;x++)land[z*N+x].x=terrain((x-256)*8,(z-256)*8);
 for(int z=0;z<N;z++)for(int x=0;x<N;x++){
  V n=V{at(x-1,z)-at(x+1,z),16,at(x,z-1)-at(x,z+1)}.unit();
  land[z*N+x]={at(x,z),n.x,n.y,n.z};
 }
}
SDL_GPUDevice* gpu;
SDL_Window* win;
void require(bool ok,const char* msg){
 if(ok)return;
 std::string err=std::string(msg)+" "+SDL_GetError();
 SDL_Log("%s",err.c_str());SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"GeoFlow",err.c_str(),win);exit(1);
}
SDL_GPUShader* shader(const char* name,bool vertex){
 size_t len=0;auto bytes=(Uint8*)SDL_LoadFile((std::string(SDL_GetBasePath())+name).c_str(),&len);
 require(bytes,"SPIR-V");
 SDL_GPUShaderCreateInfo info{};
 info.code=bytes;info.code_size=len;info.entrypoint="main";info.format=SDL_GPU_SHADERFORMAT_SPIRV;
 info.stage=vertex?SDL_GPU_SHADERSTAGE_VERTEX:SDL_GPU_SHADERSTAGE_FRAGMENT;
 info.num_storage_buffers=vertex?1:0;info.num_uniform_buffers=1;
 auto sh=SDL_CreateGPUShader(gpu,&info);SDL_free(bytes);require(sh,name);return sh;
}
void upload(SDL_GPUBuffer* buffer){
 generate();
 Uint32 bytes=land.size()*sizeof(Quad);
 SDL_GPUTransferBufferCreateInfo t{};t.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;t.size=bytes;
 auto transfer=SDL_CreateGPUTransferBuffer(gpu,&t);require(transfer,"transfer");
 void* data=SDL_MapGPUTransferBuffer(gpu,transfer,false);require(data,"map");
 SDL_memcpy(data,land.data(),bytes);SDL_UnmapGPUTransferBuffer(gpu,transfer);
 auto cmd=SDL_AcquireGPUCommandBuffer(gpu);
 auto pass=SDL_BeginGPUCopyPass(cmd);
 SDL_GPUTransferBufferLocation src{transfer,0};SDL_GPUBufferRegion dst{buffer,0,bytes};
 SDL_UploadToGPUBuffer(pass,&src,&dst,true);SDL_EndGPUCopyPass(pass);
 require(SDL_SubmitGPUCommandBuffer(cmd),"upload");SDL_ReleaseGPUTransferBuffer(gpu,transfer);
}
void home(){eye={55,235,-850};yaw=-.06f;pitch=-.19f;}
void capture(bool active){look=active;SDL_SetWindowRelativeMouseMode(win,active);}
void setupUI(){
 auto& io=ImGui::GetIO();io.IniFilename=nullptr;
 io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf",17);
 auto& s=ImGui::GetStyle();
 s.WindowRounding=5;s.FrameRounding=3;s.FramePadding={8,5};s.ItemSpacing={8,9};s.WindowPadding={17,15};s.GrabMinSize=10;
 auto c=s.Colors;
 c[ImGuiCol_WindowBg]={.068,.085,.098,.96};c[ImGuiCol_Border]={.44,.48,.5,.5};
 c[ImGuiCol_Text]={.92,.93,.91,1};c[ImGuiCol_TextDisabled]={.59,.66,.68,1};
 c[ImGuiCol_FrameBg]=c[ImGuiCol_Button]={.16,.19,.205,1};
 c[ImGuiCol_FrameBgHovered]=c[ImGuiCol_ButtonHovered]={.28,.33,.34,1};
 c[ImGuiCol_SliderGrab]=c[ImGuiCol_CheckMark]={1,.69,.27,1};
 c[ImGuiCol_SliderGrabActive]={1,.84,.42,1};
}
bool controls(){
 using namespace ImGui;
 const auto size=GetIO().DisplaySize;
 constexpr auto flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings;
 const ImVec4 gold(1,.72f,.32f,1);
 bool rebuild=false;
 SetNextWindowPos({18,18});SetNextWindowSize({264,0});
 Begin("tools",nullptr,flags);
 TextColored(gold,"G  /  F");SameLine();Text("   GeoFlow");SameLine(180);TextDisabled("%03d",seed);
 Separator();
 TextDisabled("РЕЛЬЕФ");
 auto slider=[](const char* title,const char* id,float* value,float lo,float hi,const char* fmt){
  TextUnformatted(title);SetNextItemWidth(-1);SliderFloat(id,value,lo,hi,fmt,ImGuiSliderFlags_AlwaysClamp);
 };
 slider("Высота гор","##r",&relief,.45f,1.7f,"%.2f x");
 rebuild=IsItemDeactivatedAfterEdit();
 slider("Уровень воды","##w",&sea,-60,200,"%.0f м");
 slider("Солнце","##s",&sun,.14f,1.8f,"%.2f");
 slider("Дымка","##f",&fog,0,2,"%.2f");
 Checkbox("Горизонтали  /  25 м",&lines);
 if(Button("Другой ландшафт",{-1,32})){seed++;rebuild=true;}
 Separator();TextDisabled("КАМЕРА");
 if(Button("Озеро",{68,29}))home();SameLine();
 if(Button("Хребет",{74,29})){eye={1150,770,350};yaw=-1.98f;pitch=-.5f;}SameLine();
 if(Button("План",{70,29})){eye={0,3240,0};yaw=0;pitch=-1.569f;}
 Text("Скорость    %.0f м/с",speed);End();
 SetNextWindowPos({size.x-18,18},ImGuiCond_Always,{1,0});
 Begin("overview",nullptr,flags);
 TextDisabled("СЕВЕР   ↑       4.1 км");auto o=GetCursorScreenPos();auto dl=GetWindowDrawList();
 for(int y=0;y<52;y++)for(int x=0;x<52;x++){
  float h=at(x*512/52,512-y*512/52);
  int b=clamp(int(h*.22f+65),55,225);
  dl->AddRectFilled({o.x+x*3,o.y+y*3},{o.x+x*3+3,o.y+y*3+3},h<sea?IM_COL32(29,91,110,255):IM_COL32(b,b+20,b,255));
 }
 float x=o.x+78+eye.x*156/4096,y=o.y+78-eye.z*156/4096;
 dl->AddCircleFilled({x,y},4,IM_COL32(255,185,69,255));
 dl->AddLine({x,y},{x+15*sinf(yaw),y-15*cosf(yaw)},IM_COL32(255,200,90,255),2);
 Dummy({156,156});Text("X %+.0f   Z %+.0f",eye.x,eye.z);TextColored(gold,"Высота   %.0f м",eye.y);End();
 SetNextWindowPos({size.x/2,size.y-14},ImGuiCond_Always,{.5f,1});
 Begin("keys",nullptr,flags);
 Text("ПКМ  обзор     WASD  полёт     Q/E  высота     Shift  ускорение     Tab  панели");End();
 return rebuild;
}

int main(int argc,char** argv){
 SDL_SetMainReady();require(SDL_Init(SDL_INIT_VIDEO),"SDL");
 win=SDL_CreateWindow("GeoFlow    /    Terrain Studio",1400,850,SDL_WINDOW_RESIZABLE);
 require(win,"Window");SDL_SetWindowMinimumSize(win,860,620);
 gpu=SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV,false,"vulkan");require(gpu,"Vulkan");
 require(SDL_ClaimWindowForGPUDevice(gpu,win),"Swapchain");
 auto format=SDL_GetGPUSwapchainTextureFormat(gpu,win);
 SDL_GPUColorTargetDescription target{};target.format=format;
 SDL_GPUGraphicsPipelineCreateInfo desc{};
 desc.vertex_shader=shader("terrain.vert.spv",true);desc.fragment_shader=shader("terrain.frag.spv",false);
 desc.primitive_type=SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
 desc.rasterizer_state.enable_depth_clip=true;
 desc.target_info.num_color_targets=1;desc.target_info.color_target_descriptions=&target;
 desc.target_info.has_depth_stencil_target=true;desc.target_info.depth_stencil_format=SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
 desc.depth_stencil_state.enable_depth_test=true;desc.depth_stencil_state.enable_depth_write=true;
 desc.depth_stencil_state.compare_op=SDL_GPU_COMPAREOP_LESS;
 auto pipeline=SDL_CreateGPUGraphicsPipeline(gpu,&desc);require(pipeline,"Pipeline");
 SDL_ReleaseGPUShader(gpu,desc.vertex_shader);SDL_ReleaseGPUShader(gpu,desc.fragment_shader);
 SDL_GPUBufferCreateInfo buf{};buf.usage=SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;buf.size=land.size()*sizeof(Quad);
 auto terrainBuffer=SDL_CreateGPUBuffer(gpu,&buf);require(terrainBuffer,"Terrain");upload(terrainBuffer);
 ImGui::CreateContext();setupUI();ImGui_ImplSDL3_InitForSDLGPU(win);
 ImGui_ImplSDLGPU3_InitInfo info{};info.Device=gpu;info.ColorTargetFormat=format;
 require(ImGui_ImplSDLGPU3_Init(&info),"UI");
 SDL_GPUTexture* depth=nullptr;Uint32 width=0,height=0;
 bool run=true;Uint64 last=SDL_GetTicks();
 while(run){
  SDL_Event ev;
  while(SDL_PollEvent(&ev)){
   ImGui_ImplSDL3_ProcessEvent(&ev);
   if(ev.type==SDL_EVENT_QUIT||ev.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)run=false;
   if(ev.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&ev.button.button==3&&!ImGui::GetIO().WantCaptureMouse)capture(true);
   if((ev.type==SDL_EVENT_MOUSE_BUTTON_UP&&ev.button.button==3)||ev.type==SDL_EVENT_WINDOW_FOCUS_LOST)capture(false);
   if(ev.type==SDL_EVENT_MOUSE_MOTION&&look){yaw+=ev.motion.xrel*.003f;pitch=clamp(pitch-ev.motion.yrel*.003f,-1.569f,1.56f);}
   if(ev.type==SDL_EVENT_MOUSE_WHEEL&&!ImGui::GetIO().WantCaptureMouse)speed=clamp(speed*powf(1.2f,ev.wheel.y),5.f,900.f);
   if(ev.type==SDL_EVENT_KEY_DOWN&&!ev.key.repeat){
    if(ev.key.scancode==SDL_SCANCODE_TAB)ui=!ui;
    if(ev.key.scancode==SDL_SCANCODE_ESCAPE)capture(false);
    if(ev.key.scancode==SDL_SCANCODE_F)home();
    if(ev.key.scancode==SDL_SCANCODE_F11)SDL_SetWindowFullscreen(win,!(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN));
   }
  }
  if(!run)break;
  Uint64 now=SDL_GetTicks();float dt=std::min(.06f,(now-last)*.001f);last=now;
  ImGui_ImplSDLGPU3_NewFrame();ImGui_ImplSDL3_NewFrame();ImGui::NewFrame();
  if(ui&&controls())upload(terrainBuffer);
  ImGui::Render();
  float cy=cosf(yaw),sy=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);
  V forward{sy*cp,sp,cy*cp},right{cy,0,-sy},up{-sy*sp,cp,-cy*sp};
  auto k=SDL_GetKeyboardState(nullptr);
  if(!ImGui::GetIO().WantTextInput){
   float step=dt*speed*(k[SDL_SCANCODE_LSHIFT]?4:1);
   eye=eye+(forward*(k[SDL_SCANCODE_W]-k[SDL_SCANCODE_S])+right*(k[SDL_SCANCODE_D]-k[SDL_SCANCODE_A])+V{0,float(k[SDL_SCANCODE_E]-k[SDL_SCANCODE_Q]),0})*step;
  }
  eye.x=clamp(eye.x,-2040.f,2040.f);eye.z=clamp(eye.z,-2040.f,2040.f);
  int gx=int(eye.x/8+256),gz=int(eye.z/8+256);
  eye.y=clamp(eye.y,std::max({sea,at(gx,gz),at(gx+1,gz),at(gx,gz+1),at(gx+1,gz+1)})+3,3800.f);
  auto cmd=SDL_AcquireGPUCommandBuffer(gpu);require(cmd,"Commands");
  SDL_GPUTexture* swap=nullptr;Uint32 w,h;
  require(SDL_WaitAndAcquireGPUSwapchainTexture(cmd,win,&swap,&w,&h),"Surface");
  if(!swap){SDL_SubmitGPUCommandBuffer(cmd);SDL_Delay(32);continue;}
  if(!depth||width!=w||height!=h){
   if(depth)SDL_ReleaseGPUTexture(gpu,depth);
   SDL_GPUTextureCreateInfo t{};t.type=SDL_GPU_TEXTURETYPE_2D;t.format=SDL_GPU_TEXTUREFORMAT_D32_FLOAT;t.usage=SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
   t.width=width=w;t.height=height=h;t.layer_count_or_depth=1;t.num_levels=1;
   depth=SDL_CreateGPUTexture(gpu,&t);require(depth,"Depth");
  }
  SDL_GPUColorTargetInfo col{};col.texture=swap;col.load_op=SDL_GPU_LOADOP_CLEAR;col.store_op=SDL_GPU_STOREOP_STORE;
  SDL_GPUDepthStencilTargetInfo ds{};ds.texture=depth;ds.clear_depth=1;ds.load_op=SDL_GPU_LOADOP_CLEAR;ds.store_op=SDL_GPU_STOREOP_DONT_CARE;ds.cycle=true;
  auto pass=SDL_BeginGPURenderPass(cmd,&col,1,&ds);
  SDL_BindGPUGraphicsPipeline(pass,pipeline);
  Scene scene{{eye.x,eye.y,eye.z,.63f*w/h},{forward.x,forward.y,forward.z,.63f},{right.x,right.y,right.z,0},{up.x,up.y,up.z,float(now%1000000)*.001f},{sea,sun,float(lines),fog}};
  SDL_PushGPUVertexUniformData(cmd,0,&scene,sizeof(scene));SDL_PushGPUFragmentUniformData(cmd,0,&scene,sizeof(scene));
  SDL_BindGPUVertexStorageBuffers(pass,0,&terrainBuffer,1);
  SDL_DrawGPUPrimitives(pass,3+512*512*6,1,0,0);
  SDL_EndGPURenderPass(pass);
  if(ui){
   auto draw=ImGui::GetDrawData();ImGui_ImplSDLGPU3_PrepareDrawData(draw,cmd);
   col.load_op=SDL_GPU_LOADOP_LOAD;
   pass=SDL_BeginGPURenderPass(cmd,&col,1,nullptr);
   ImGui_ImplSDLGPU3_RenderDrawData(draw,cmd,pass);
   SDL_EndGPURenderPass(pass);
  }
  require(SDL_SubmitGPUCommandBuffer(cmd),"Present");
 }
 SDL_WaitForGPUIdle(gpu);
 ImGui_ImplSDLGPU3_Shutdown();ImGui_ImplSDL3_Shutdown();ImGui::DestroyContext();
 if(depth)SDL_ReleaseGPUTexture(gpu,depth);
 SDL_ReleaseGPUBuffer(gpu,terrainBuffer);SDL_ReleaseGPUGraphicsPipeline(gpu,pipeline);
 SDL_ReleaseWindowFromGPUDevice(gpu,win);SDL_DestroyGPUDevice(gpu);SDL_DestroyWindow(win);SDL_Quit();
 return 0;
}
