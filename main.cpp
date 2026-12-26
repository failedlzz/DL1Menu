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
#include "theme.h"
#include "spawn.h"
#include "patches.h"
#include "fly.h"
#include "extras.h"
#include "autofire.h"
#include "teleport.h"
#include "controls.h"
#include "overlay.h"
#include "menu.h"
#include "settings.h"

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
        if(w>=VK_F2&&w<=VK_F5)return 0;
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
// Everything that needs a nudge once per frame.
static void updateFeatures(bool focused){
    bool live=focused&&!unloading, playing=live&&!menu;
    pollHotkeys(live); pollBinds(live);
    updateFly(focused); updateTeleport(); updateBoost(playing); updateAutoFire(playing); if(!unloading)updateMaxQueue();
    static bool menuWas=false;
    if(spotsDirty||(menuWas&&!menu)){ saveSettings(); spotsDirty=false; }
    menuWas=menu;
}
static HRESULT WINAPI hkPresent(IDXGISwapChain* sc,UINT a,UINT b){
    if(unloaded)return oPresent(sc,a,b);
    if(!dev){
        if(FAILED(sc->GetDevice(__uuidof(ID3D11Device),(void**)&dev)))return oPresent(sc,a,b);
        dev->GetImmediateContext(&ctx); DXGI_SWAP_CHAIN_DESC d; sc->GetDesc(&d); wnd=d.OutputWindow;
        ImGui::CreateContext(); ImGui::GetIO().IniFilename=nullptr; ImGui::GetIO().ConfigInputTrickleEventQueue=false; loadFonts(); pinkTheme();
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
        updateFeatures(GetForegroundWindow()==wnd);
        ImGui::GetIO().MouseDrawCursor=menu;
        ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame();
        updateMouse(menu,wnd);
        ImGui::NewFrame();
        if(!unloading)drawOverlay();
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
