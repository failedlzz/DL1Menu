// Hold to fire: while the real left button is held, send repeated clicks.
#pragma once
static volatile bool lmbHeld=false;
static bool autoFire=false; static float fireRate=10;

// A low-level hook sees the real button; our own SendInput clicks are flagged and ignored.
static LRESULT CALLBACK lmbHook(int code,WPARAM w,LPARAM l){
    if(code==HC_ACTION&&!(((MSLLHOOKSTRUCT*)l)->flags&LLMHF_INJECTED)){
        if(w==WM_LBUTTONDOWN)lmbHeld=true;
        if(w==WM_LBUTTONUP)lmbHeld=false;
    }
    return CallNextHookEx(nullptr,code,w,l);
}
static void clickButton(DWORD flag){ INPUT in{}; in.type=INPUT_MOUSE; in.mi.dwFlags=flag; SendInput(1,&in,sizeof in); }

static void updateAutoFire(bool allowed){ // once per frame
    static bool running=false,down=true; static ULONGLONG next=0;
    if(!(autoFire&&allowed&&lmbHeld)){
        if(running&&down)clickButton(MOUSEEVENTF_LEFTUP); // never leave a fake press stuck, or you swing forever
        running=false; return;
    }
    ULONGLONG now=GetTickCount64(), half=(ULONGLONG)(500.0f/(fireRate<1?1:fireRate));
    if(!running){ running=true; down=true; next=now+half; return; } // your real press is the first shot
    if(now<next)return;
    down=!down; clickButton(down?MOUSEEVENTF_LEFTDOWN:MOUSEEVENTF_LEFTUP); next=now+half;
}
