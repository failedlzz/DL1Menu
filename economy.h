// Money and crafting-item editors. A small stub on a game instruction records
// the local player (in RSI); values are then written from the game thread.
#pragma once
static volatile uintptr_t ecoPlayer=0;

static bool readable(uintptr_t p,size_t n){
    MEMORY_BASIC_INFORMATION m;
    return p>0x10000&&VirtualQuery((void*)p,&m,sizeof m)&&m.State==MEM_COMMIT
        &&!(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&p+n<=(uintptr_t)m.BaseAddress+m.RegionSize;
}
static uintptr_t safe(uintptr_t p){ return readable(p,8)?*(uintptr_t*)p:0; }
static uintptr_t ecoData(){ return ecoPlayer?safe(ecoPlayer+0x938):0; }
// which: 0x40 = money, 0x88 = Hellraid cash
static int* wallet(int which){
    uintptr_t d=ecoData(), w=d?safe(d+which):0;
    return w&&readable(w+0x40,4)?(int*)(w+0x40):nullptr;
}
static int fillCrafting(int amount){
    uintptr_t d=ecoData(), list=d?safe(d+0x58):0;
    if(!list||!readable(list+0x40,10))return 0;
    short n=*(short*)(list+0x48); uintptr_t arr=*(uintptr_t*)(list+0x40); int done=0;
    for(int i=0;i<n;i++){
        uintptr_t item=safe(arr+i*8);
        if(item&&readable(item+0x40,4)){ *(int*)(item+0x40)=amount; done++; }
    }
    return done;
}

static void hookEconomy(){
    const uint8_t pat[]={0x4C,0x8B,0x06,0x48,0x8D,0x54,0x24,0x78,0x48,0x8B,0xCE,0x48,0x8B,0xF8};
    auto* nt=(IMAGE_NT_HEADERS*)(G+((IMAGE_DOS_HEADER*)G)->e_lfanew);
    uintptr_t at=0, end=G+nt->OptionalHeader.SizeOfImage;
    auto* s=IMAGE_FIRST_SECTION(nt);
    for(int i=0;i<nt->FileHeader.NumberOfSections&&!at;i++){
        if(!(s[i].Characteristics&IMAGE_SCN_MEM_EXECUTE))continue;
        uintptr_t p=G+s[i].VirtualAddress, e=p+s[i].Misc.VirtualSize;
        for(;p+sizeof pat<=e&&e<=end;p++) if(!memcmp((void*)p,pat,sizeof pat)){ at=p; break; }
    }
    if(!at){ status="Money/crafting: game code not found"; return; }
    auto* c=(uint8_t*)VirtualAlloc(0,64,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!c)return;
    uint64_t slot=(uint64_t)&ecoPlayer;
    // push rax; mov rax,&slot; mov [rax],rsi; pop rax; jmp [trampoline]
    const uint8_t code[]={0x50,0x48,0xB8, 0,0,0,0,0,0,0,0, 0x48,0x89,0x30,0x58,0xFF,0x25,0,0,0,0};
    memcpy(c,code,sizeof code); memcpy(c+3,&slot,8);
    void* tramp=nullptr;
    if(MH_CreateHook((void*)at,c,&tramp)==MH_OK)memcpy(c+sizeof code,&tramp,8);
}
