// Stops the game reading mouse/keyboard while the menu is open.
#pragma once
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

typedef UINT(WINAPI*RawData_t)(HRAWINPUT,UINT,LPVOID,PUINT,UINT); static RawData_t oRawData;
static UINT WINAPI hkRawData(HRAWINPUT h,UINT cmd,LPVOID data,PUINT size,UINT hs){
    UINT r=oRawData(h,cmd,data,size,hs);
    if(menu&&data&&cmd==RID_INPUT&&r!=(UINT)-1&&r>hs)memset((char*)data+hs,0,r-hs);
    return r;
}
typedef UINT(WINAPI*RawBuf_t)(PRAWINPUT,PUINT,UINT); static RawBuf_t oRawBuf;
static UINT WINAPI hkRawBuf(PRAWINPUT data,PUINT size,UINT hs){
    UINT r=oRawBuf(data,size,hs);
    return (menu&&data&&r!=(UINT)-1)?0:r;
}
typedef HRESULT(WINAPI*State_t)(void*,DWORD,LPVOID); static State_t oState[2];
typedef HRESULT(WINAPI*Data_t)(void*,DWORD,LPDIDEVICEOBJECTDATA,LPDWORD,DWORD); static Data_t oData[2];
// Exclusive DirectInput freezes the Windows cursor. Pry it out of the game's hands.
typedef HRESULT(WINAPI*Acq_t)(void*); static Acq_t oAcq[2];
template<int N> static HRESULT WINAPI hkAcq(void* d){ return menu?DIERR_OTHERAPPHASPRIO:oAcq[N](d); }
static void unacquire(void* d){ ((HRESULT(WINAPI*)(void*))(*(void***)d)[8])(d); }
template<int N> static HRESULT WINAPI hkState(void* d,DWORD n,LPVOID p){
    if(menu){ unacquire(d); if(p)memset(p,0,n); return DIERR_INPUTLOST; }
    HRESULT r=oState[N](d,n,p); if(menu&&SUCCEEDED(r)&&p)memset(p,0,n); return r; }
template<int N> static HRESULT WINAPI hkData(void* d,DWORD n,LPDIDEVICEOBJECTDATA p,LPDWORD count,DWORD f){
    if(menu){ unacquire(d); if(count)*count=0; return DIERR_INPUTLOST; }
    HRESULT r=oData[N](d,n,p,count,f); if(menu&&SUCCEEDED(r)&&count)*count=0; return r; }

template<int N> static void hookDI(const GUID& iid){
    void* di=nullptr;
    if(FAILED(DirectInput8Create(GetModuleHandleA(0),DIRECTINPUT_VERSION,iid,&di,0)))return;
    // IDirectInput8: slot 3 = CreateDevice. Device: 9 = GetDeviceState, 10 = GetDeviceData.
    typedef HRESULT(WINAPI*Create_t)(void*,REFGUID,void**,void*);
    void* dev=nullptr;
    if(SUCCEEDED(((Create_t)(*(void***)di)[3])(di,GUID_SysMouse,&dev,0))){
        void** vt=*(void***)dev;
        MH_CreateHook(vt[7],(void*)hkAcq<N>,(void**)&oAcq[N]);
        MH_CreateHook(vt[9],(void*)hkState<N>,(void**)&oState[N]);
        MH_CreateHook(vt[10],(void*)hkData<N>,(void**)&oData[N]);
        ((IUnknown*)dev)->Release();
    }
    ((IUnknown*)di)->Release();
}
static void hookInput(){
    MH_CreateHook((void*)GetRawInputData,(void*)hkRawData,(void**)&oRawData);
    MH_CreateHook((void*)GetRawInputBuffer,(void*)hkRawBuf,(void**)&oRawBuf);
    hookDI<0>(IID_IDirectInput8A); hookDI<1>(IID_IDirectInput8W);
}
