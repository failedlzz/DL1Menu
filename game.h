#pragma once
#include <cmath>
struct Vec3{float x,y,z;};
enum{ITEM,ENTITY,BOOM,MONEY,COINS,CRAFT,XP};
struct Cmd{int type,id,qty;char name[256];};
static std::mutex qlock; static std::vector<Cmd> queue_;
static const char* status="Ready";
static bool rapidFire=false,infiniteAmmo=false;
static uintptr_t G,E_;
static void push(const Cmd& c){ std::lock_guard<std::mutex> l(qlock); if(queue_.size()<32)queue_.push_back(c); }
template<class R,class...A> static R call(uintptr_t fn,A...a){ return ((R(*)(A...))fn)(a...); }
static uintptr_t rd(uintptr_t p){ return p?*(uintptr_t*)p:0; }

typedef Vec3*(*GetPos_t)(void*,Vec3*); static GetPos_t getPos;

static uintptr_t findRtti(const char* name){
    auto* nt=(IMAGE_NT_HEADERS*)(G+((IMAGE_DOS_HEADER*)G)->e_lfanew);
    auto* s=IMAGE_FIRST_SECTION(nt); int n=nt->FileHeader.NumberOfSections;
    uintptr_t end=G+nt->OptionalHeader.SizeOfImage; size_t len=strlen(name)+1;
    auto scan=[&](size_t step,auto match)->uintptr_t{
        for(int i=0;i<n;i++){ if(!(s[i].Characteristics&IMAGE_SCN_MEM_READ))continue;
            uintptr_t p=G+s[i].VirtualAddress,e=p+s[i].Misc.VirtualSize;
            for(;p+32<=e;p+=step) if(match(p))return p; }
        return 0; };
    uintptr_t str=scan(1,[&](uintptr_t p){ return *(char*)p==name[0]&&!memcmp((void*)p,name,len); });
    if(!str)return 0;
    uint32_t td=(uint32_t)(str-0x10-G);
    for(int i=0;i<n;i++){
        uintptr_t p=G+s[i].VirtualAddress,e=p+s[i].Misc.VirtualSize;
        for(;p+24<=e;p+=4){
            uintptr_t col=p-12;
            if(*(uint32_t*)p!=td||col<G||*(uint32_t*)col!=1||*(uint32_t*)(col+0x14)!=(uint32_t)(col-G))continue;
            uintptr_t slot=scan(8,[&](uintptr_t q){ uintptr_t f=*(uintptr_t*)(q+8); return *(uintptr_t*)q==col&&f>=G&&f<end; });
            if(!slot)continue;
            uintptr_t obj=scan(8,[&](uintptr_t q){ return q!=slot&&*(uintptr_t*)q==slot+8; });
            if(obj)return obj;
        }
    }
    return 0;
}

static void giveItem(uintptr_t player,int id){
    int key=id;
    if(!call<void*>(G+0x6f9e40,&key,0)){ status="Invalid item ID"; return; }
    alignas(16) uint8_t ctx[0x200]={};
    call<void>(G+0x6f27e0,(void*)ctx);
    static int seedCtx=0;
    if(!seedCtx){ // brute force 2 million damage rolls once. yes, really. the freeze is normal
        uintptr_t rng=call<uintptr_t>(G+0x6f4a20);
        uint32_t h=0; for(const char* c="Damage";*c;c++)h=h*0x61+(uint8_t)*c;
        float best=-1e30f; uint32_t bi=0;
        for(uint32_t i=0;i<=0x1fffff;i++){ float v=call<float>(G+0x6f9c10,rng,5,h+i); if(v>best){best=v;bi=i;} }
        seedCtx=(int)((bi<<10)|0x3fd);
    }
    call<void>(G+0x6f3350,(void*)ctx,&key,seedCtx,0,(uintptr_t)0,(uintptr_t)0,0,0);
    call<void>(G+0x6fa610,(void*)ctx,player,6);
}

static bool scaleOn=false,gravityOn=false; static float zombieSize=2.0f,gravity=1.6f;

// The game rolls a random size between two fields when a character finishes loading,
// which steamrolled our first attempt. So rig the roll, then keep nagging for a few seconds.
struct Resize{ uintptr_t obj,vtbl; float size; ULONGLONG until; };
static std::vector<Resize> resizing;
static void rigScale(uintptr_t o){
    for(int off:{0xAB4,0xAB8,0xAC0,0xAC4})*(float*)(o+off)=zombieSize;
}
static void applyResizes(){
    static auto setScale=(void(*)(void*,const Vec3*))GetProcAddress((HMODULE)E_,"?SetLocalScale@IControlObject@@QEAAXAEBVvec3@@@Z");
    if(!setScale){ resizing.clear(); return; }
    ULONGLONG now=GetTickCount64();
    for(size_t i=0;i<resizing.size();){
        Resize& r=resizing[i]; MEMORY_BASIC_INFORMATION m;
        bool there=VirtualQuery((void*)r.obj,&m,sizeof m)&&m.State==MEM_COMMIT&&!(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))
            &&rd(r.obj-0x10)==r.vtbl&&*(float*)(r.obj+0xAB4)==r.size; // still the same guy, not recycled memory
        if(!there||now>r.until){ resizing.erase(resizing.begin()+i); continue; }
        Vec3 v{r.size,r.size,r.size}; setScale((void*)(r.obj-0x10),&v); i++;
    }
}

static void spawnHuman(uintptr_t level,uintptr_t player,const char* name){
    static uintptr_t rtti=0;
    if(!rtti)rtti=findRtti(".?AV?$CRTTIGameScript@VHumanAI@@@@");
    if(!rtti){ status="HumanAI RTTI not found"; return; }
    char full[256]; int len=snprintf(full,sizeof full,"Character;%s",name);
    if(len<=0||len>=256)return;
    struct{const char* p;uint32_t len,cap;} str={full,(uint32_t)len,(uint32_t)len};
    Vec3 pos{}; getPos((void*)player,&pos);
    uintptr_t o=call<uintptr_t>(E_+0x253a30,level+0x10,rtti,(uintptr_t)0,&str);
    if(!o){ status="CreateObject failed (check the name)"; return; }
    if(scaleOn)rigScale(o); // before the game gets a chance to roll its own
    *(uint8_t*)(o+0x8e5)=0; *(uint8_t*)(o+0x15ad)=1; *(uint32_t*)(o+0xe40)=0;
    alignas(16) float m[16]={}; alignas(16) float basis[4]={0,0,0,1}; Vec3 zero{};
    call<void>(G+0x1131450,(void*)m,(void*)basis,&zero,&pos);
    uintptr_t base=o-0x28;
    call<void>(rd(rd(base)+0x2c8),base,(void*)m);
    call<void>(E_+0x252340,o,level+0x10);
    call<void>(G+0x1103880,o-0x10,1.0f);
    call<void>(G+0x181e50,base);
    if(scaleOn){ resizing.push_back({o,rd(o-0x10),zombieSize,GetTickCount64()+5000}); status="Spawned, resized"; }
}

static void explode(uintptr_t player){
    Vec3 pos{}; getPos((void*)player,&pos);
    uintptr_t o=call<uintptr_t>(E_+0x253a30,player,G+0x1c7d070,(uintptr_t)1,(void*)0);
    if(!o)return;
    alignas(16) uint8_t b[0x100]={};
    call<void>(G+0x296c80,(void*)b);
    *(float*)(b+0x28)=4000; *(float*)(b+0x2c)=500; *(float*)(b+0x34)=500;
    memcpy(b+0x38,&pos,sizeof pos);
    *(int*)(b+0xd0)=3; b[0xd4]=1; *(uint64_t*)(b+0xd8)=0; *(int*)(b+0xe0)=1;
    call<void>(G+0x9ed6a0,o,(void*)b);
}

static bool alive(uintptr_t o){ return o&&rd(rd(o+8)+0xe8); }
typedef uintptr_t(*Tick_t)(void*); static Tick_t oTick;
#include "economy.h"
#include "skills.h"
// FOV goes through the engine's own exported functions. No magic addresses this time.
static bool fovOn=false; static float fovValue=90;
static void updateFov(uintptr_t level){
    static auto camera=(void*(*)(void*))GetProcAddress((HMODULE)E_,"?GetActiveCamera@ILevel@@QEBAPEAVIBaseCamera@@XZ");
    static auto get=(float(*)(void*))GetProcAddress((HMODULE)E_,"?GetFOV@IBaseCamera@@QEAAMXZ");
    static auto set=(void(*)(void*,float))GetProcAddress((HMODULE)E_,"?SetFOV@IBaseCamera@@QEAAXM@Z");
    static bool applied=false; static float original=0;
    if((!fovOn&&!applied)||!level||!camera||!get||!set)return;
    void* cam=camera((void*)level); if(!cam)return;
    if(fovOn){ if(!applied){ original=get(cam); applied=true; } set(cam,fovValue); }
    else{ set(cam,original); applied=false; }
}
static void updateGravity(uintptr_t level){
    static auto enable=(void(*)(void*,bool))GetProcAddress((HMODULE)E_,"?NonDefaultGravityEnable@ILevel@@QEAAX_N@Z");
    static auto set=(void(*)(void*,int,const Vec3*))GetProcAddress((HMODULE)E_,"?SetNonDefaultGravity@ILevel@@QEAAXHAEBVvec3@@@Z");
    static bool applied=false;
    if((!gravityOn&&!applied)||!level||!enable||!set)return;
    if(gravityOn){ Vec3 g{0,-gravity,0}; for(int i=0;i<3;i++)set((void*)level,i,&g); }
    enable((void*)level,gravityOn); applied=gravityOn;
}
// Disco sun. The most important feature in this whole project.
static bool discoOn=false,discoPink=false; static float discoSpeed=0.5f,discoBright=1.0f;
typedef void(*SunSet_t)(void*,const Vec3*); static SunSet_t oSunSet;
static Vec3 discoColour(){
    float t=(float)((GetTickCount64()%100000)/1000.0)*discoSpeed*6.2831853f;
    auto wave=[&](float shift){ return 0.5f+0.5f*sinf(t+shift); };
    Vec3 c{wave(0),wave(2.094f),wave(4.189f)};
    if(discoPink)c={1.0f, 0.1f+0.4f*wave(0), 0.45f+0.4f*wave(1.5f)};
    c.x*=discoBright; c.y*=discoBright; c.z*=discoBright;
    return c;
}
// The weather keeps repainting the sun behind our back, so we intercept the paintbrush.
static void hkSunSet(void* level,const Vec3* wanted){
    Vec3 c=discoColour(); oSunSet(level,discoOn?&c:wanted);
}
static void updateDisco(uintptr_t level){
    static auto get=(Vec3*(*)(void*,Vec3*))GetProcAddress((HMODULE)E_,"?GetSunColor@ILevel@@QEAA?AVvec3@@XZ");
    auto set=oSunSet;
    static uintptr_t who=0; static Vec3 original{};
    if((!discoOn&&!who)||!level||!get||!set)return;
    if(!discoOn){ if(who==level)set((void*)level,&original); who=0; return; }
    if(who!=level){ get((void*)level,&original); who=level; }
    Vec3 c=discoColour();
    set((void*)level,&c);
}
static uintptr_t hkTick(void* self){
    std::vector<Cmd> todo; { std::lock_guard<std::mutex> l(qlock); todo.swap(queue_); }
    if(!todo.empty()){
        uintptr_t player=rd(rd(G+0x1c16358)+0x780);
        uintptr_t level=rd(rd(rd(G+0x1c16348)+0x540)+0xb0);
        if(!level||!alive(player))status="Load into a save first";
        else for(auto& c:todo){
            if(c.type==XP){ addXp(c.id,c.qty); continue; }
            if(c.type==MONEY||c.type==COINS){ int* w=wallet(c.type==MONEY?0x40:0x88); if(w)*w=c.qty; status=w?"Money set":"Player data not ready"; continue; }
            if(c.type==CRAFT){ status=fillCrafting(c.qty)?"Crafting items filled":"No crafting items found yet"; continue; }
            status="Spawned";
            if(c.type==BOOM)explode(player);
            else for(int i=0;i<c.qty;i++){ if(c.type==ITEM)giveItem(player,c.id); else spawnHuman(level,player,c.name); }
        }
    }
    uintptr_t r=oTick(self);
    uintptr_t level=rd(rd(rd(G+0x1c16348)+0x540)+0xb0);
    updateFov(level); // after the game, so it can't overwrite us
    updateGravity(level);
    applyResizes();
    updateDisco(level);
    return r;
}

typedef uintptr_t U;
typedef double(*Rate_t)(U,U,U,U); static Rate_t oRate;
static double hkRate(U a,U b,U c,U d){ double r=oRate(a,b,c,d); return rapidFire?0.0:r; }
typedef U(*Ammo_t)(U,U,U,U,U,float*,U,U); static Ammo_t oAmmo;
static U hkAmmo(U a,U b,U c,U d,U e,float* v,U g,U h){
    if(infiniteAmmo&&(!v||(v[0]==0&&v[1]==0&&v[2]==0)))h=0;
    return oAmmo(a,b,c,d,e,v,g,h);
}

static void initGame(uintptr_t game,HMODULE engine){
    G=game; E_=(uintptr_t)engine;
    getPos=(GetPos_t)GetProcAddress(engine,"?GetWorldPosition@IControlObject@@QEBA?AVvec3@@XZ");
    if(!getPos){ status="Unsupported game version"; return; }
    MH_CreateHook((void*)(E_+0x5db200),(void*)hkTick,(void**)&oTick);
    MH_CreateHook((void*)(G+0xd9f770),(void*)hkRate,(void**)&oRate);
    MH_CreateHook((void*)(G+0xb9eef0),(void*)hkAmmo,(void**)&oAmmo);
}
