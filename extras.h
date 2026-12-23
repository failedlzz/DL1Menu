// Speed and jump sliders, favourites, and saved settings.
#pragma once
struct Stat{ const char* label; float value,max; bool on; };
static Stat speed={"Speed hack",1.5f,3,false};
static Stat jump ={"High jump",2,4,false};

// The old speed/jump addresses were duds. Fly can move us just fine, so cheat that way:
// see how far the game moved you this frame, then shove you a bit further.
static void updateBoost(bool input){ // once per frame
    static float last[3]; static bool have=false; static uintptr_t lastObj=0; static ULONGLONG jumpUntil=0;
    uintptr_t o=flyObj;
    if((!speed.on&&!jump.on)||flying||!o||!readable(o+0xBC,12)){ have=false; return; }
    float* pos=(float*)(o+0xBC);
    if(input&&(GetAsyncKeyState(VK_SPACE)&0x8000))jumpUntil=GetTickCount64()+600;
    if(have&&o==lastObj){
        float dx=pos[0]-last[0], dy=pos[1]-last[1], dz=pos[2]-last[2];
        if(dx*dx+dy*dy+dz*dz<4){ // anything bigger is a teleport or a load, hands off
            float s=speed.value<speed.max?speed.value:speed.max, j=jump.value<jump.max?jump.value:jump.max;
            if(speed.on&&input){ pos[0]+=dx*(s-1); pos[2]+=dz*(s-1); }
            if(jump.on&&dy>0&&GetTickCount64()<jumpUntil)pos[1]+=dy*(j-1);
        }
    }
    memcpy(last,pos,sizeof last); have=true; lastObj=o;
}
static void drawStat(Stat& s){
    if(s.value>s.max)s.value=s.max; // old .ini files still think 9x is a thing
    ImGui::PushID(s.label);
    ImGui::Checkbox(s.label,&s.on); ImGui::SliderFloat("Multiplier",&s.value,1,s.max,"%.1fx");
    ImGui::PopID();
}

static std::vector<int> favItems,favEnts; // indexes into ITEMS / ENTITIES

template<class F> static void favourites(std::vector<int>& fav,int& sel,F name){
    ImGui::PushID(&fav);
    bool has=false; for(int i:fav)has=has||i==sel;
    if(ImGui::Button(has?"Remove favourite":"Add favourite")){
        if(has){ for(size_t k=0;k<fav.size();k++)if(fav[k]==sel){ fav.erase(fav.begin()+k); break; } }
        else fav.push_back(sel);
    }
    if(fav.empty()){ ImGui::PopID(); return; }
    ImGui::TextUnformatted("Favourites (click to select)");
    if(ImGui::BeginChild("favs",ImVec2(0,90),ImGuiChildFlags_Borders)){
        for(int i:fav){ ImGui::PushID(i); if(ImGui::Selectable(name(i),i==sel))sel=i; ImGui::PopID(); }
    }
    ImGui::EndChild();
    ImGui::PopID();
}
