// Speed and jump sliders, favourites, and saved settings.
#pragma once
struct Stat{ const char* label; uint32_t off[4]; float value,max,original; bool on,applied; };
static Stat speed={"Speed hack",{0xD0,0,0x1388,8},9,30,0,false,false};
static Stat jump ={"High jump",{0xD0,0,0x14F0,8},3,30,0,false,false};

static float* statPtr(const Stat& s){
    uintptr_t p=G+0x1c11278;
    for(uint32_t o:s.off){ uintptr_t n=safe(p); if(!n)return nullptr; p=n+o; }
    return readable(p,4)?(float*)p:nullptr;
}
static void updateStat(Stat& s){ // once per frame; restores the old value when switched off
    if(!s.on&&!s.applied)return;
    float* f=statPtr(s); if(!f){ s.applied=false; return; }
    if(s.on){ if(!s.applied){ s.original=*f; s.applied=true; } *f=s.value; }
    else{ *f=s.original; s.applied=false; }
}
static void drawStat(Stat& s){
    ImGui::PushID(s.label);
    ImGui::Checkbox(s.label,&s.on); ImGui::SliderFloat("Value",&s.value,1,s.max,"%.1f");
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
