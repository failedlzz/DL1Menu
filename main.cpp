// Offsets are for one game build. If an update breaks this, well... shit.
#include <windows.h>
#include <d3d11.h>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <mutex>
#include <vector>
#include "MinHook.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
#include "game.h"
static bool menu=true,unloading=false,unloaded=false,reverted=false;
static HMODULE selfModule; static HANDLE mouseThread; static DWORD mouseThreadId;
static int itemId=1024,itemQty=1,entQty=1; static char entName[256]="Volatile_Super";
static void spawnItem(){ push({ITEM,itemId,itemQty,""}); }
static void spawnEntity(){ Cmd c{ENTITY,0,entQty,""}; memcpy(c.name,entName,sizeof c.name); push(c); }
#include "lists.h"
static int itemSel=0,entSel=0;
static void spawnListItem(){ push({ITEM,(int)ITEMS[itemSel].id,itemQty,""}); }
static void spawnListEntity(){ Cmd c{ENTITY,0,entQty,""}; snprintf(c.name,sizeof c.name,"%s",ENTITIES[entSel]); push(c); }

template<class F> static void picker(const char* label,int& sel,int count,ImGuiTextFilter& filter,F name){
    if(!ImGui::BeginCombo(label,name(sel),ImGuiComboFlags_HeightLarge))return;
    if(ImGui::IsWindowAppearing()){ filter.Clear(); ImGui::SetKeyboardFocusHere(); }
    filter.Draw("Search");
    ImGui::BeginChild("list",ImVec2(0,250));
    std::vector<int> shown; for(int i=0;i<count;i++)if(filter.PassFilter(name(i)))shown.push_back(i);
    ImGuiListClipper clip; clip.Begin((int)shown.size());
    while(clip.Step())for(int r=clip.DisplayStart;r<clip.DisplayEnd;r++){ int i=shown[r];
        ImGui::PushID(i);
        if(ImGui::Selectable(name(i),i==sel)){ sel=i; ImGui::CloseCurrentPopup(); }
        ImGui::PopID(); }
    ImGui::EndChild(); ImGui::EndCombo();
}
static int repeatMs=200;
// Spawn on press, repeat while held. The delay stops one tap becoming fifty zombies.
static void pollHotkeys(bool focused){
    static const int keys[]={VK_F2,VK_F3,VK_F4,VK_F5};
    static void(*const act[])()={spawnItem,spawnEntity,spawnListItem,spawnListEntity};
    static ULONGLONG next[4]={}; ULONGLONG now=GetTickCount64();
    for(int i=0;i<4;i++){
        if(!focused||!(GetAsyncKeyState(keys[i])&0x8000)){ next[i]=0; continue; }
        if(!next[i]){ act[i](); next[i]=now+350; }
        else if(now>=next[i]){ act[i](); next[i]=now+repeatMs; }
    }
}
static int money=500000,coins=500000,craft=1000;
static void valueRow(const char* label,const char* button,int type,int& v){
    ImGui::PushID(button);
    if(ImGui::InputInt(label,&v,100,10000))v=v<0?0:(v>999999999?999999999:v);
    if(ImGui::Button(button))push({type,0,v,""});
    ImGui::PopID();
}
static void pinkTheme(){
    ImGui::StyleColorsDark(); ImVec4* c=ImGui::GetStyle().Colors;
    const ImVec4 pink(1.0f,0.36f,0.68f,1),hot(1.0f,0.52f,0.78f,1),deep(0.55f,0.10f,0.34f,1),black(0.03f,0.02f,0.03f,0.96f),dim(0.16f,0.07f,0.12f,1);
    c[ImGuiCol_WindowBg]=c[ImGuiCol_PopupBg]=black; c[ImGuiCol_ChildBg]=ImVec4(0,0,0,0);
    c[ImGuiCol_Text]=ImVec4(1.0f,0.90f,0.95f,1); c[ImGuiCol_Border]=deep;
    c[ImGuiCol_TitleBg]=c[ImGuiCol_TitleBgCollapsed]=dim; c[ImGuiCol_TitleBgActive]=deep;
    c[ImGuiCol_FrameBg]=dim; c[ImGuiCol_FrameBgHovered]=ImVec4(0.30f,0.10f,0.21f,1); c[ImGuiCol_FrameBgActive]=deep;
    c[ImGuiCol_Button]=c[ImGuiCol_Header]=deep; c[ImGuiCol_ButtonHovered]=c[ImGuiCol_HeaderHovered]=ImVec4(0.80f,0.20f,0.52f,1);
    c[ImGuiCol_ButtonActive]=c[ImGuiCol_HeaderActive]=pink;
    c[ImGuiCol_CheckMark]=c[ImGuiCol_SliderGrab]=pink; c[ImGuiCol_SliderGrabActive]=hot;
    c[ImGuiCol_Separator]=deep; c[ImGuiCol_ScrollbarBg]=black; c[ImGuiCol_ScrollbarGrab]=deep;
    c[ImGuiCol_ScrollbarGrabHovered]=c[ImGuiCol_ScrollbarGrabActive]=pink;
    c[ImGuiCol_ResizeGrip]=deep; c[ImGuiCol_ResizeGripHovered]=c[ImGuiCol_ResizeGripActive]=pink;
    c[ImGuiCol_TextSelectedBg]=deep;
    c[ImGuiCol_Tab]=c[ImGuiCol_TabDimmed]=dim; c[ImGuiCol_TabHovered]=pink;
    c[ImGuiCol_TabSelected]=c[ImGuiCol_TabDimmedSelected]=deep; c[ImGuiCol_TabSelectedOverline]=hot;
    c[ImGuiCol_NavHighlight]=pink;
}
#include "patches.h"
#include "fly.h"
#include "extras.h"
#include "autofire.h"
#include "teleport.h"
#include "controls.h"
static bool classic=false;
static void itemSection(){
    static ImGuiTextFilter itemFilter;
    ImGui::SeparatorText("Item  [F2]");
    ImGui::InputInt("Item ID",&itemId); ImGui::SliderInt("Item qty",&itemQty,1,100);
    if(ImGui::Button("Spawn item"))spawnItem();
        ImGui::SeparatorText("Item list  [F4]");
    picker("Item##list",itemSel,IM_ARRAYSIZE(ITEMS),itemFilter,[](int i){return ITEMS[i].name;});
    ImGui::Text("ID: %u (uses item qty)",ITEMS[itemSel].id);
    if(ImGui::Button("Spawn list item"))spawnListItem();
    favourites(favItems,itemSel,[](int i){return ITEMS[i].name;});
}
static void entitySection(){
    static ImGuiTextFilter entFilter;
    ImGui::SeparatorText("Entity  [F3]");
    ImGui::InputText("Entity name",entName,sizeof entName); ImGui::SliderInt("Entity qty",&entQty,1,100);
    if(ImGui::Button("Spawn entity"))spawnEntity();
    ImGui::SeparatorText("Entity list  [F5]");
    picker("Entity##list",entSel,IM_ARRAYSIZE(ENTITIES),entFilter,[](int i){return ENTITIES[i];});
    ImGui::Text("Uses entity qty");
    if(ImGui::Button("Spawn list entity"))spawnListEntity();
    favourites(favEnts,entSel,[](int i){return ENTITIES[i];});
}
static void moneySection(){
    ImGui::SeparatorText("Crafting and locks");
    toggle("Free crafting"); toggle("No crafting waste"); toggle("Instant lockpicking");
    ImGui::SeparatorText("Money and crafting");
    if(!ecoData())ImGui::TextUnformatted("Waiting for player data...");
    else{ int* a=wallet(0x40); int* b=wallet(0x88); ImGui::Text("Current: %d money, %d Hellraid",a?*a:0,b?*b:0); }
    valueRow("Money","Set money",MONEY,money);
    valueRow("Hellraid cash","Set Hellraid cash",COINS,coins);
    valueRow("Crafting amount","Fill crafting items",CRAFT,craft);
}
static void playerSection(){
    ImGui::SeparatorText("Survival and combat");
    toggle("God mode"); toggle("Unlimited ammo"); toggle("Shoot without ammo");
    toggle("No recoil"); toggle("Unbreakable melee");
    toggle("Weapons in safe zones"); toggle("Infinite grapple"); toggle("No grabs"); toggle("Unlimited breath"); toggle("Weapon duplication");
    ImGui::SeparatorText("Shooting");
    ImGui::Checkbox("Hold to fire",&autoFire);
    ImGui::SliderFloat("Shots per second",&fireRate,2,20,"%.0f");
    ImGui::TextWrapped("Warning: hold to fire may be broken for melee weapons.");
    ImGui::SeparatorText("Movement");
    drawStat(speed); drawStat(jump);
    ImGui::SeparatorText("View");
    ImGui::Checkbox("FOV changer",&fovOn); ImGui::SliderFloat("FOV",&fovValue,40,130,"%.0f deg");
    ImGui::SeparatorText("Fly mode");
    ImGui::Checkbox("Fly (G)",&flying);
    ImGui::SliderFloat("Fly speed",&flySpeed,0.25f,3.0f,"%.2fx");
    ImGui::TextUnformatted(flyObj?"WASD move, SPACE up, SHIFT down":"Waiting for player position...");
    if(ImGui::Button("Explosion"))push({BOOM,0,1,""});
    ImGui::Checkbox("Rapid fire",&rapidFire);
}
static void applyShape(){
    ImGuiStyle& s=ImGui::GetStyle(); ImGuiStyle def; 
    s.WindowRounding=classic?def.WindowRounding:10; s.FrameRounding=s.GrabRounding=classic?0:6;
    s.TabRounding=classic?def.TabRounding:6; s.PopupRounding=classic?0:8;
    s.WindowPadding=classic?def.WindowPadding:ImVec2(14,12);
    s.FramePadding=classic?def.FramePadding:ImVec2(8,5);
    s.ItemSpacing=classic?def.ItemSpacing:ImVec2(8,7);
    s.WindowTitleAlign=classic?def.WindowTitleAlign:ImVec2(0.5f,0.5f);
    s.SeparatorTextBorderSize=classic?def.SeparatorTextBorderSize:1;
}
static void funSection(){
    ImGui::SeparatorText("Zombie size");
    ImGui::Checkbox("Resize spawns",&scaleOn); ImGui::SliderFloat("Size",&zombieSize,0.2f,4.0f,"%.2fx");
    ImGui::TextWrapped("Only changes things you spawn while this is ticked.");
    ImGui::SeparatorText("Disco sun");
    ImGui::Checkbox("Disco",&discoOn); ImGui::SameLine(); ImGui::Checkbox("Pink only",&discoPink);
    ImGui::SliderFloat("Disco speed",&discoSpeed,0.1f,3,"%.1f");
    ImGui::SliderFloat("Brightness",&discoBright,0.2f,5,"%.1f");
    ImGui::SeparatorText("Gravity");
    ImGui::Checkbox("Moon gravity",&gravityOn); ImGui::SliderFloat("Gravity",&gravity,0.5f,9.8f,"%.1f");
}
static void xpSection(){
    static int skill=0,amount=1000;
    ImGui::SeparatorText("Skill XP");
    int n=skillCount(); if(!n){ ImGui::TextUnformatted("Waiting for skill data..."); return; }
    for(int i=0;i<n;i++){
        uintptr_t e=skillEntry(i); if(!e)continue;
        char label[96]; snprintf(label,sizeof label,"Skill %d: XP %u, counters %u/%u",i,*(uint32_t*)(e+8),*(uint16_t*)(e+0x14),*(uint16_t*)(e+0x16));
        if(ImGui::RadioButton(label,skill==i))skill=i;
    }
    if(ImGui::InputInt("XP to add",&amount,100,1000))amount=amount<1?1:(amount>100000?100000:amount);
    if(ImGui::Button("Add XP"))push({XP,skill,amount,""});
}
static void draw(){
    applyShape();
    ImGui::SetNextWindowSize(ImVec2(440,0),ImGuiCond_FirstUseEver);
    ImGui::Begin("Lz's Internal (INSERT to hide)###dl1",&menu);
    ImGui::Text("Status: %s",status);
    ImGui::Checkbox("Classic look",&classic);
    ImGui::PushItemWidth(-130);
    if(classic){ itemSection(); entitySection(); moneySection(); xpSection(); playerSection(); funSection(); ImGui::SeparatorText("Teleport"); drawTeleport(); ImGui::SeparatorText("Hotkeys"); drawBinds(); }
    else if(ImGui::BeginTabBar("tabs")){
        if(ImGui::BeginTabItem("Weapons & Items")){ itemSection(); ImGui::EndTabItem(); }
        if(ImGui::BeginTabItem("Spawns")){ entitySection(); ImGui::EndTabItem(); }
        if(ImGui::BeginTabItem("Inventory")){ moneySection(); xpSection(); ImGui::EndTabItem(); }
        if(ImGui::BeginTabItem("Player")){ playerSection(); ImGui::EndTabItem(); }
        if(ImGui::BeginTabItem("Fun")){ funSection(); ImGui::EndTabItem(); }
        if(ImGui::BeginTabItem("Teleport")){ drawTeleport(); ImGui::EndTabItem(); }
        if(ImGui::BeginTabItem("Hotkeys")){ drawBinds(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::Separator();
    ImGui::SliderInt("Hold repeat (ms)",&repeatMs,50,1000);
    if(ImGui::Button("All cheats off",ImVec2(-1,0)))cheatsOff();
    if(ImGui::Button("Unload menu",ImVec2(-1,0)))unloading=true;
    ImGui::PopItemWidth();
    ImGui::End();
}
static char iniPath[MAX_PATH];
static void saveSettings(){
    FILE* f=fopen(iniPath,"w"); if(!f)return;
    fprintf(f,"main %d %d %d %d %d %d %d %d\n",itemId,itemQty,entQty,money,coins,craft,repeatMs,(int)classic);
    fprintf(f,"float %f %f %f\n",flySpeed,speed.value,jump.value);
    fprintf(f,"name %s\n",entName);
    fprintf(f,"fovdeg %f\n",fovValue);
    fprintf(f,"rate %f\n",fireRate);
    for(int i=0;i<IM_ARRAYSIZE(binds);i++)fprintf(f,"key %d %d\n",i,binds[i].key);
    for(auto& s:spots)fprintf(f,"spot %f %f %f %s\n",s.pos[0],s.pos[1],s.pos[2],s.name);
    for(int i:favItems)fprintf(f,"item %s\n",ITEMS[i].name);
    for(int i:favEnts)fprintf(f,"ent %s\n",ENTITIES[i]);
    fclose(f);
}
static void loadSettings(HMODULE self){
    GetModuleFileNameA(self,iniPath,MAX_PATH);
    char* slash=strrchr(iniPath,'\\'); if(!slash)return;
    snprintf(slash+1,MAX_PATH-(slash+1-iniPath),"LzInternal.ini");
    FILE* f=fopen(iniPath,"r"); if(!f)return;
    char line[320];
    while(fgets(line,sizeof line,f)){
        line[strcspn(line,"\r\n")]=0; int c=0;
        if(sscanf(line,"main %d %d %d %d %d %d %d %d",&itemId,&itemQty,&entQty,&money,&coins,&craft,&repeatMs,&c)==8)classic=c!=0;
        else if(sscanf(line,"float %f %f %f",&flySpeed,&speed.value,&jump.value)==3){}
        else if(sscanf(line,"fovdeg %f",&fovValue)==1){}
        else if(sscanf(line,"rate %f",&fireRate)==1){}
        else if(!strncmp(line,"key ",4)){ int i,k; if(sscanf(line+4,"%d %d",&i,&k)==2&&i>=0&&i<IM_ARRAYSIZE(binds))binds[i].key=k; }
        else if(!strncmp(line,"spot ",5)){ Spot s{}; if(sscanf(line+5,"%f %f %f %31[^\n]",&s.pos[0],&s.pos[1],&s.pos[2],s.name)==4)spots.push_back(s); }
        else if(!strncmp(line,"name ",5))snprintf(entName,sizeof entName,"%.255s",line+5);
        else if(!strncmp(line,"item ",5)){ for(int i=0;i<IM_ARRAYSIZE(ITEMS);i++)if(!strcmp(ITEMS[i].name,line+5)){ favItems.push_back(i); break; } }
        else if(!strncmp(line,"ent ",4)){ for(int i=0;i<IM_ARRAYSIZE(ENTITIES);i++)if(!strcmp(ENTITIES[i],line+4)){ favEnts.push_back(i); break; } }
    }
    fclose(f);
}
static ID3D11Device* dev; static ID3D11DeviceContext* ctx; static HWND wnd; static WNDPROC oldProc;
typedef HRESULT(WINAPI*Present_t)(IDXGISwapChain*,UINT,UINT); static Present_t oPresent;

typedef BOOL(WINAPI*SetPos_t)(int,int); static SetPos_t oSetPos;
typedef BOOL(WINAPI*Clip_t)(const RECT*); static Clip_t oClip;
static BOOL WINAPI hkSetPos(int x,int y){ return menu?TRUE:oSetPos(x,y); }
static BOOL WINAPI hkClip(const RECT* r){ return oClip(menu?nullptr:r); }

#include "input.h"
#include "vmouse.h"
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_KEYDOWN&&!(l&(1<<30))){
        if(w==VK_INSERT){menu=!menu;return 0;}
        if(w==VK_F2)return 0;
        if(w==VK_F3)return 0;
        if(w==VK_F4)return 0;
        if(w==VK_F5)return 0;
    }
    if(menu){ if(!(m>=WM_MOUSEFIRST&&m<=WM_MOUSELAST))ImGui_ImplWin32_WndProcHandler(h,m,w,l);
        if((m>=WM_MOUSEFIRST&&m<=WM_MOUSELAST&&m!=WM_LBUTTONUP&&m!=WM_RBUTTONUP&&m!=WM_MBUTTONUP)||m==WM_KEYDOWN||m==WM_CHAR||m==WM_INPUT)return DefWindowProcW(h,m,w,l); }
    return CallWindowProcW(oldProc,h,m,w,l);
}
// Unhook, wait for stragglers, then free the DLL. Skip the wait and enjoy your crash.
static DWORD WINAPI unloadThread(LPVOID){
    PostThreadMessageW(mouseThreadId,WM_QUIT,0,0);
    WaitForSingleObject(mouseThread,2000); CloseHandle(mouseThread);
    Sleep(200);
    MH_DisableHook(MH_ALL_HOOKS);
    Sleep(1000);
    MH_Uninitialize();
    FreeLibraryAndExitThread(selfModule,0);
}
// Put the game back how we found it. Forgetting this is how god mode outlived the menu.
static void revertAll(){
    saveSettings(); menu=false; capturing=-1;
    cheatsOff(); reverted=true;
    { std::lock_guard<std::mutex> l(qlock); queue_.clear(); }
}
static HRESULT WINAPI hkPresent(IDXGISwapChain* sc,UINT a,UINT b){
    if(unloaded)return oPresent(sc,a,b);
    if(!dev){
        if(FAILED(sc->GetDevice(__uuidof(ID3D11Device),(void**)&dev)))return oPresent(sc,a,b);
        dev->GetImmediateContext(&ctx); DXGI_SWAP_CHAIN_DESC d; sc->GetDesc(&d); wnd=d.OutputWindow;
        ImGui::CreateContext(); ImGui::GetIO().IniFilename=nullptr; ImGui::GetIO().ConfigInputTrickleEventQueue=false; pinkTheme();
        ImGui_ImplWin32_Init(wnd); ImGui_ImplDX11_Init(dev,ctx);
        oldProc=(WNDPROC)SetWindowLongPtrW(wnd,GWLP_WNDPROC,(LONG_PTR)proc);
    }
    ID3D11Texture2D* bb=nullptr; ID3D11RenderTargetView* rtv=nullptr;
    if(SUCCEEDED(sc->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&bb))){ dev->CreateRenderTargetView(bb,nullptr,&rtv); bb->Release(); }
    if(rtv){
        // The game holds the cursor hostage. Free it now, hand it back on close.
        static bool wasOpen=false; static RECT gameClip;
        if(unloading)revertAll();
        if(menu){ if(!wasOpen)GetClipCursor(&gameClip); RECT r; GetClientRect(wnd,&r); MapWindowPoints(wnd,nullptr,(POINT*)&r,2); oClip(&r); }
        else if(wasOpen)oClip(&gameClip);
        wasOpen=menu;
        pollHotkeys(!unloading&&GetForegroundWindow()==wnd);
        updateFly(GetForegroundWindow()==wnd);
        updateTeleport(); if(spotsDirty){ saveSettings(); spotsDirty=false; }
        pollBinds(!unloading&&GetForegroundWindow()==wnd);
        updateBoost(!unloading&&!menu&&GetForegroundWindow()==wnd);
        updateAutoFire(!unloading&&!menu&&GetForegroundWindow()==wnd);
        static bool menuWas=false; if(menuWas&&!menu)saveSettings(); menuWas=menu;
        ImGui::GetIO().MouseDrawCursor=menu;
        ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame();
        updateMouse(menu,wnd);
        ImGui::NewFrame();
        if(menu)draw();
        ImGui::Render();
        ID3D11RenderTargetView* old=nullptr; ID3D11DepthStencilView* ds=nullptr; ctx->OMGetRenderTargets(1,&old,&ds);
        ctx->OMSetRenderTargets(1,&rtv,nullptr); ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        ctx->OMSetRenderTargets(1,&old,ds); if(old)old->Release(); if(ds)ds->Release(); rtv->Release();
        if(reverted){
            unloaded=true;
            SetWindowLongPtrW(wnd,GWLP_WNDPROC,(LONG_PTR)oldProc);
            ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
            ctx->Release(); dev->Release();
            CloseHandle(CreateThread(0,0,unloadThread,0,0,0));
        }
    }
    return oPresent(sc,a,b);
}

static DWORD WINAPI init(LPVOID self){
    selfModule=(HMODULE)self; loadSettings(selfModule);
    HMODULE g,e;
    while(!(g=GetModuleHandleA("gamedll_x64_rwdi.dll"))||!(e=GetModuleHandleA("engine_x64_rwdi.dll")))Sleep(500);
    HWND tmp=CreateWindowA("STATIC","",WS_OVERLAPPED,0,0,8,8,0,0,0,0);
    DXGI_SWAP_CHAIN_DESC d{}; d.BufferCount=1; d.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM; d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; d.OutputWindow=tmp; d.SampleDesc.Count=1; d.Windowed=TRUE;
    IDXGISwapChain* sc; ID3D11Device* dv; ID3D11DeviceContext* cx;
    if(FAILED(D3D11CreateDeviceAndSwapChain(0,D3D_DRIVER_TYPE_HARDWARE,0,0,0,0,D3D11_SDK_VERSION,&d,&sc,&dv,0,&cx)))return 1;
    void** vt=*(void***)sc; MH_Initialize();
    initGame((uintptr_t)g,e);
    hookEconomy();
    findPatches();
    if(void* sun=(void*)GetProcAddress(e,"?SetSunColor@ILevel@@QEAAXAEBVvec3@@@Z"))MH_CreateHook(sun,(void*)hkSunSet,(void**)&oSunSet);
    hookFly();
    MH_CreateHook(vt[8],(void*)hkPresent,(void**)&oPresent);
    MH_CreateHook((void*)SetCursorPos,(void*)hkSetPos,(void**)&oSetPos);
    MH_CreateHook((void*)ClipCursor,(void*)hkClip,(void**)&oClip);
    hookInput();
    mouseThread=CreateThread(0,0,rawThread,0,0,&mouseThreadId);
    MH_EnableHook(MH_ALL_HOOKS);
    sc->Release(); dv->Release(); cx->Release(); DestroyWindow(tmp); return 0;
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD r,LPVOID){ if(r==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);CloseHandle(CreateThread(0,0,init,h,0,0));} return TRUE; }
