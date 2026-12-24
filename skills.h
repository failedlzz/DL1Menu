// Skill XP. The old menus fed this function a pointer for a different game version, hence the fireworks.
// Call it exactly how the game does, on the game thread, and only after checking everything.
#pragma once
static uintptr_t skillData(){ return safe(G+0x1C122C8); }
static int skillCount(){
    uintptr_t s=skillData(); if(!s||!readable(s+0x40,10))return 0;
    int n=*(uint16_t*)(s+0x48); return n>0&&n<=16?n:0;
}
static uintptr_t skillEntry(int i){ // 32 bytes each: table, XP at +8, two level counters at +14h/+16h
    if(i<0||i>=skillCount())return 0;
    uintptr_t e=safe(skillData()+0x40)+(uintptr_t)i*32;
    return readable(e,32)&&safe(e)?e:0;
}
static void addXp(int category,int amount){
    const uint8_t expect[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10};
    if(!readable(G+0xC3F3F0,sizeof expect)||memcmp((void*)(G+0xC3F3F0),expect,sizeof expect)){ status="XP: wrong game version"; return; }
    if(!skillEntry(category)){ status="XP: that skill isn't available"; return; }
    int cat=category;
    typedef bool(*AddXp_t)(uintptr_t,int,bool,int*,bool);
    bool ok=((AddXp_t)(G+0xC3F3F0))(skillData(),amount,true,&cat,cat==3); // survivor XP needs the secret handshake
    status=ok?"XP added":"XP refused (maxed or locked)";
}
