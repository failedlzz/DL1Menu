// Fly mode. G toggles, WASD moves along the camera, SPACE up, SHIFT down.
#pragma once
static volatile uintptr_t flyObj=0;
static bool flying=false;
static float flySpeed=1.0f;

// Steals the player's position object (R8) from a game instruction.
// It lives in the engine DLL, not the game DLL. Ask me how long that took.
static void hookFly(){
    uint8_t* at=findPattern("F3 41 0F 10 90 BC ?? ?? ?? ?? 8D 54 24 40 F3 41 0F 10 98 C0 00 00 00 48 8D 4C 24 70 F3 41 0F 10 A0 C4 00 00 00");
    if(!at){ status="Fly: game code not found"; return; }
    auto* c=(uint8_t*)VirtualAlloc(0,64,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!c)return;
    // pushfq; push rax; cmp dword [r8+114h],100; jne +13; mov rax,&flyObj; mov [rax],r8; pop rax; popfq; jmp [trampoline]
    const uint8_t code[]={0x9C,0x50, 0x41,0x83,0xB8,0x14,0x01,0,0,0x64, 0x75,0x0D,
        0x48,0xB8,0,0,0,0,0,0,0,0, 0x4C,0x89,0x00, 0x58,0x9D, 0xFF,0x25,0,0,0,0};
    uint64_t slot=(uint64_t)&flyObj;
    memcpy(c,code,sizeof code); memcpy(c+14,&slot,8);
    void* tramp=nullptr;
    if(MH_CreateHook(at,c,&tramp)==MH_OK)memcpy(c+sizeof code,&tramp,8);
}

// Call once per frame.
static void updateFly(bool focused){
    static bool gWas=false,anchored=false; static float height=0; static uintptr_t last=0;
    auto down=[](int k){ return (GetAsyncKeyState(k)&0x8000)!=0; };
    bool g=focused&&!menu&&down('G'); if(g&&!gWas){ flying=!flying; } gWas=g;
    uintptr_t o=flyObj, cam=E_+0xaaaca0;
    if(!flying||!o||!readable(o+0xBC,12)||!readable(cam,48)){ anchored=false; return; }
    float* pos=(float*)(o+0xBC); const float* m=(const float*)cam;
    if(!anchored||o!=last){ height=pos[1]; anchored=true; last=o; }
    bool input=focused&&!menu;
    if(input&&down(VK_SPACE)) height=pos[1]+=0.7f*flySpeed;
    else if(input&&down(VK_SHIFT)) height=pos[1]-=0.01f*flySpeed;
    else pos[1]=height;
    float side=0,fwd=0, step=0.35f*flySpeed;
    if(input){ if(down('W'))fwd+=step; if(down('S'))fwd-=step; if(down('A'))side-=step; if(down('D'))side+=step; }
    float dy=m[1]*side+m[9]*fwd;
    pos[0]+=m[0]*side+m[8]*fwd;
    pos[1]+=dy; height+=dy;
    pos[2]+=m[2]*side+m[10]*fwd;
}
