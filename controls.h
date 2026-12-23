// FOV slider, "All cheats off" and rebindable toggle hotkeys.
#pragma once
static float fovValue=10, fovOriginal=0; static bool fovOn=false, fovApplied=false;
static void updateFov(){ // once per frame
    if(!fovOn&&!fovApplied)return;
    uintptr_t a=safe(E_+0xA3F390), b=a?safe(a+0xC0):0;
    if(!b||!readable(b+0xB4,4)){ fovApplied=false; return; }
    float* f=(float*)(b+0xB4);
    if(fovOn){ if(!fovApplied){ fovOriginal=*f; fovApplied=true; } *f=fovValue; }
    else{ *f=fovOriginal; fovApplied=false; }
}
static void cheatsOff(){
    autoFire=false; flying=false; rapidFire=false; infiniteAmmo=false; fovOn=false; speed.on=jump.on=false;
    for(auto& p:patches)if(p.on){ p.on=false; setPatch(p,false); }
}
static void flipPatch(const char* label){
    bool on=false; for(auto& p:patches)if(!strcmp(p.label,label))on=on||p.on;
    for(auto& p:patches)if(!strcmp(p.label,label)&&p.at){ p.on=!on; setPatch(p,!on); }
}

struct Bind{ const char* label; int key; void(*act)(); bool was; };
static Bind binds[]={
    {"God mode",VK_F6,[]{ flipPatch("God mode"); },false},
    {"Unlimited ammo",VK_F7,[]{ flipPatch("Unlimited ammo"); },false},
    {"Speed hack",VK_F8,[]{ speed.on=!speed.on; },false},
    {"High jump",VK_F9,[]{ jump.on=!jump.on; },false},
    {"All cheats off",VK_END,[]{ cheatsOff(); },false},
    {"Hold to fire",VK_F11,[]{ autoFire=!autoFire; },false},
};
static int capturing=-1;

static bool keyDown(int k){ return (GetAsyncKeyState(k)&0x8000)!=0; }
static void pollBinds(bool focused){
    if(capturing>=0){ // wait for the next key press; ESC clears the binding
        static bool armed=false; int hit=0;
        for(int k=8;k<255;k++){
            bool taken=k==VK_INSERT||(k>=VK_F2&&k<=VK_F5)||k=='G'||(k>=VK_SHIFT&&k<=VK_MENU)||(k>=VK_LSHIFT&&k<=VK_RMENU);
            if(!taken&&keyDown(k)){ hit=k; break; }
        }
        if(!hit)armed=true;
        else if(armed&&focused){ binds[capturing].key=hit==VK_ESCAPE?0:hit; binds[capturing].was=true; capturing=-1; armed=false; }
        return;
    }
    for(auto& b:binds){
        bool d=focused&&b.key&&keyDown(b.key);
        if(d&&!b.was)b.act();
        b.was=d;
    }
}
static void drawBinds(){
    for(int i=0;i<IM_ARRAYSIZE(binds);i++){
        char name[64]="none";
        if(binds[i].key){
            LONG sc=(LONG)MapVirtualKeyA(binds[i].key,MAPVK_VK_TO_VSC)<<16;
            if(binds[i].key>=VK_PRIOR&&binds[i].key<=VK_DELETE)sc|=1<<24; // End, Home, arrows
            GetKeyNameTextA(sc,name,sizeof name);
        }
        ImGui::PushID(i);
        if(ImGui::Button(capturing==i?"Press a key...":name,ImVec2(140,0)))capturing=i;
        ImGui::SameLine(); ImGui::TextUnformatted(binds[i].label);
        ImGui::PopID();
    }
}
