// All the on/off cheats: find some bytes, stomp on them, put them back later.
#pragma once
struct Patch{
    const char* label; const char* pattern; uint8_t bytes[9]; size_t len;
    uint8_t* at; uint8_t orig[9]; bool on;
};
static Patch patches[]={
    {"God mode","48 83 EC 28 80 B9 ?? ?? ?? ?? 00 74 57 48 81 C1 ?? ?? ?? ?? 48 8B 01 FF 90 ?? ?? ?? ?? 84",{0xC3,0x90,0x90,0x90},4},
    {"No recoil","F3 44 0F 11 8D ?? ?? ?? ?? 66 0F 6E CB 0F 5B C9",{0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90},9},
    {"Unbreakable melee","48 8B C4 55 41 55 48 8D 68 A1 48 81 EC ?? ?? ?? ?? 48 89 58 10 4C 8B E9 48 89 70 18 48 89",{0xC3,0x90,0x90},3},
    {"Shoot without ammo","0F 8F ?? ?? ?? ?? 49 8B 07 49 8B CF FF 50 28 84 C0",{0xE9,0,0,0,0,0x90},6},
    {"Unlimited ammo","E8 ?? ?? ?? ?? 49 8B 07 49 8B CF FF 50 20 48 8B C8 E8 ?? ?? ?? ?? 84 C0",{0x90,0x90,0x90,0x90,0x90},5},
    {"Unlimited ammo","E8 ?? ?? ?? ?? 49 8B 07 49 8B CF FF 50 20 41 8B 97 58 01 00 00 48 8B C8 4C 8B 00",{0x90,0x90,0x90,0x90,0x90},5},
    {"Instant lockpicking","0F 2F 83 ?? ?? ?? ?? 73 12 48 39 73 10 48 0F 44 CE 48 8B 01",{0x90,0x90,0x90,0x90,0x90,0x90,0x90},7},
    {"Free crafting","85 C0 ?? ?? 66 ?? ?? CB 66 ?? ?? C0 ?? ?? C9 ?? ?? C0 F3 ?? ?? C8 F3 ?? ?? C9",{0x90,0x90},2},
    {"Free crafting","4C 3B C1 0F 84 ?? ?? ?? ?? 0F 1F 44 00 00 48 8B 03 48 85 C0",{0x90,0x90,0x90},3},
    {"No grabs","E8 ?? ?? ?? ?? 48 8B 77 40 4C 39 BE ?? ?? ?? ?? 74 09 48 8B 9E A0 09 00 00 EB 03 49 8B DF",{0x90,0x90,0x90,0x90,0x90},5},
    {"Unlimited breath","F3 0F 11 7E 10 73 09 C7 46 10 ?? ?? ?? ?? EB 0A 41 0F 2E F9 0F 85 ?? ?? ?? ?? 48 8B 06 48 8B CE",{0x90,0x90,0x90,0x90,0x90},5},
    {"Weapon duplication","7E ?? 48 8B 46 ?? 49 8B 0C 06 48 83 C1 ?? 8B 11 83 FA ??",{0x90,0x90},2},
    {"Weapon duplication","7E 36 FF CA E8 ?? ?? ?? ?? 48 8B 56 40 44 8B C5 48 8B CE 49 8B 14 16",{0x90,0x90},2},
    {"Infinite grapple","F3 0F 11 47 40 0F 87",{0x90,0x90,0x90,0x90,0x90},5},
    {"Weapons in safe zones","40 53 48 83 EC 30 48 8B D9 48 89 7C 24 48 48 8B FA 48 8B 91 ?? ?? ?? ?? 33 C9 48 8B C2 44 8B 83 ?? ?? ?? ??",{0xC3,0x90},2},
    {"No crafting waste","4C 3B C1 0F 84 ?? ?? ?? ?? 0F 1F 44 00 00 48 8B 03 48 85 C0",{0x90,0x90,0x90},3},
};

static uint8_t* findPattern(const char* text){
    std::vector<int> pat;
    for(const char* p=text;*p;){
        if(*p==' '){p++;continue;}
        if(*p=='?'){ pat.push_back(-1); p+=2; }
        else{ char* e; pat.push_back((int)strtol(p,&e,16)); p=e; }
    }
    for(uintptr_t mod:{G,E_}){
    auto* nt=(IMAGE_NT_HEADERS*)(mod+((IMAGE_DOS_HEADER*)mod)->e_lfanew);
    auto* s=IMAGE_FIRST_SECTION(nt);
    for(int i=0;i<nt->FileHeader.NumberOfSections;i++){
        if(!(s[i].Characteristics&IMAGE_SCN_MEM_EXECUTE))continue;
        uint8_t* p=(uint8_t*)mod+s[i].VirtualAddress; size_t n=s[i].Misc.VirtualSize;
        for(size_t o=0;o+pat.size()<=n;o++){
            size_t k=0; while(k<pat.size()&&(pat[k]<0||p[o+k]==pat[k]))k++;
            if(k==pat.size())return p+o;
        }
    }
    }
    return nullptr;
}
// Run before MH_EnableHook, or we end up searching for bytes we already wrecked.
static void findPatches(){ for(auto& p:patches){ p.at=findPattern(p.pattern); if(p.at)memcpy(p.orig,p.at,p.len); } }

static void setPatch(Patch& p,bool on){
    DWORD old; if(!p.at||!VirtualProtect(p.at,p.len,PAGE_EXECUTE_READWRITE,&old))return;
    if(on){
        uint8_t b[9]; memcpy(b,p.bytes,p.len);
        if(b[0]==0xE9){ // turn the conditional jump into an unconditional one, same target
            int rel; memcpy(&rel,p.at+2,4); rel+=1; memcpy(b+1,&rel,4); }
        memcpy(p.at,b,p.len);
    }else{
        bool shared=false; for(auto& q:patches)shared=shared||(&q!=&p&&q.on&&q.at==p.at);
        if(!shared)memcpy(p.at,p.orig,p.len);
    }
    VirtualProtect(p.at,p.len,old,&old); FlushInstructionCache(GetCurrentProcess(),p.at,p.len);
}
// One checkbox per label; a feature may need more than one patch, so all must be found.
static void toggle(const char* label){
    bool found=true,on=false;
    for(auto& p:patches)if(!strcmp(p.label,label)){ found=found&&p.at; on=on||p.on; }
    ImGui::BeginDisabled(!found);
    if(ImGui::Checkbox(label,&on))for(auto& p:patches)if(!strcmp(p.label,label)){ p.on=on; setPatch(p,on); }
    ImGui::EndDisabled();
    if(!found){ ImGui::SameLine(); ImGui::TextUnformatted("(not found)"); }
}
