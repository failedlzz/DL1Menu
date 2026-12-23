// Menu-owned mouse: reads raw device movement and drives ImGui's cursor,
// because asking the game nicely to let go of the cursor did absolutely nothing.
#pragma once
static std::mutex mlock;
static long mdx=0,mdy=0; static float mwheel=0;
static std::vector<std::pair<int,bool>> mclicks;
static HWND rawWnd=nullptr;

static LRESULT CALLBACK rawProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_INPUT){
        RAWINPUT in; UINT size=sizeof in;
        // call the original: our own hook blanks this data while the menu is open
        if(oRawData((HRAWINPUT)l,RID_INPUT,&in,&size,sizeof(RAWINPUTHEADER))!=(UINT)-1&&in.header.dwType==RIM_TYPEMOUSE){
            const RAWMOUSE& r=in.data.mouse; std::lock_guard<std::mutex> g(mlock);
            if(!(r.usFlags&MOUSE_MOVE_ABSOLUTE)){ mdx+=r.lLastX; mdy+=r.lLastY; }
            bool sw=GetSystemMetrics(SM_SWAPBUTTON)!=0;
            for(int b=0;b<3;b++){
                int out=(sw&&b<2)?1-b:b;
                if(r.usButtonFlags&(1<<(b*2)))mclicks.push_back({out,true});
                if(r.usButtonFlags&(2<<(b*2)))mclicks.push_back({out,false});
            }
            if(r.usButtonFlags&RI_MOUSE_WHEEL)mwheel+=(short)r.usButtonData/(float)WHEEL_DELTA;
        }
    }
    return DefWindowProcW(h,m,w,l);
}
static DWORD WINAPI rawThread(LPVOID){
    WNDCLASSW wc{}; wc.lpfnWndProc=rawProc; wc.hInstance=GetModuleHandleW(0); wc.lpszClassName=L"DL1MenuMouse";
    RegisterClassW(&wc);
    rawWnd=CreateWindowExW(0,wc.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,0,wc.hInstance,0);
    HHOOK lmb=SetWindowsHookExW(WH_MOUSE_LL,lmbHook,selfModule,0); // needs this message loop
    MSG msg; while(GetMessageW(&msg,0,0,0)>0)DispatchMessageW(&msg);
    // WM_QUIT: tidy up so no window procedure is left pointing into this DLL
    if(lmb)UnhookWindowsHookEx(lmb);
    DestroyWindow(rawWnd); rawWnd=nullptr; UnregisterClassW(wc.lpszClassName,wc.hInstance);
    return 0;
}

// Called every frame. Borrows the raw mouse while open, gives it back on close.
static void updateMouse(bool open,HWND game){
    static bool had=false; static RAWINPUTDEVICE saved; static bool haveSaved=false; static float x=0,y=0;
    if(!rawWnd)return;
    RAWINPUTDEVICE cur{}; bool found=false;
    { RAWINPUTDEVICE d[16]; UINT n=16; UINT c=GetRegisteredRawInputDevices(d,&n,sizeof d[0]);
      if(c!=(UINT)-1)for(UINT i=0;i<c;i++)if(d[i].usUsagePage==1&&d[i].usUsage==2){cur=d[i];found=true;} }
    RECT rc; GetClientRect(game,&rc);
    if(open){
        if(!had){ x=(rc.right)*0.5f; y=(rc.bottom)*0.5f; std::lock_guard<std::mutex> g(mlock); mdx=mdy=0; mwheel=0; mclicks.clear(); }
        if(!found||cur.hwndTarget!=rawWnd){ // first frame, or the game re-registered
            if(found){ saved=cur; haveSaved=true; }
            RAWINPUTDEVICE mine{1,2,RIDEV_INPUTSINK,rawWnd}; RegisterRawInputDevices(&mine,1,sizeof mine);
        }
        ImGuiIO& io=ImGui::GetIO();
        std::lock_guard<std::mutex> g(mlock);
        if(GetForegroundWindow()==game){
            x+=mdx; y+=mdy;
            x=x<0?0:(x>rc.right-1?(float)rc.right-1:x); y=y<0?0:(y>rc.bottom-1?(float)rc.bottom-1:y);
            io.AddMousePosEvent(x,y);
            for(auto& c:mclicks)io.AddMouseButtonEvent(c.first,c.second);
            if(mwheel!=0)io.AddMouseWheelEvent(0,mwheel);
        }
        mdx=mdy=0; mwheel=0; mclicks.clear();
    }else if(had){
        if(haveSaved)RegisterRawInputDevices(&saved,1,sizeof saved);
        else{ RAWINPUTDEVICE off{1,2,RIDEV_REMOVE,0}; RegisterRawInputDevices(&off,1,sizeof off); }
        haveSaved=false;
    }
    had=open;
}
