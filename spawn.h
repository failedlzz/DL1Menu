// What to spawn, the searchable dropdown, and the F2-F5 hold-to-spam keys.
#pragma once
#include "lists.h"
static int itemId=1024,itemQty=1,entQty=1; static char entName[256]="Volatile_Super";
static void spawnItem(){ push({ITEM,itemId,itemQty,""}); }
static void spawnEntity(){ Cmd c{ENTITY,0,entQty,""}; memcpy(c.name,entName,sizeof c.name); push(c); }
static int itemSel=0,entSel=0;
static void spawnListItem(){ push({ITEM,(int)ITEMS[itemSel].id,itemQty,""}); }
static void spawnListEntity(){ Cmd c{ENTITY,0,entQty,""}; snprintf(c.name,sizeof c.name,"%s",ENTITIES[entSel]); push(c); }

template<class F> static void picker(const char* label,int& sel,int count,ImGuiTextFilter& filter,F name){
    if(!ImGui::BeginCombo(label,name(sel),ImGuiComboFlags_HeightLarge))return;
    if(ImGui::IsWindowAppearing()){ filter.Clear(); ImGui::SetKeyboardFocusHere(); }
    filter.Draw("Search");
    ImGui::BeginChild("list",ImVec2(0,250));
    std::vector<int> shown; for(int i=0;i<count;i++)if(filter.PassFilter(name(i)))shown.push_back(i);
    ImGuiListClipper clip; clip.Begin((int)shown.size());
    while(clip.Step())for(int r=clip.DisplayStart;r<clip.DisplayEnd;r++){ int i=shown[r];
        ImGui::PushID(i);
        if(ImGui::Selectable(name(i),i==sel)){ sel=i; ImGui::CloseCurrentPopup(); }
        ImGui::PopID(); }
    ImGui::EndChild(); ImGui::EndCombo();
}
static int repeatMs=200;
// Spawn on press, repeat while held. The delay stops one tap becoming fifty zombies.
static void pollHotkeys(bool focused){
    static const int keys[]={VK_F2,VK_F3,VK_F4,VK_F5};
    static void(*const act[])()={spawnItem,spawnEntity,spawnListItem,spawnListEntity};
    static ULONGLONG next[4]={}; ULONGLONG now=GetTickCount64();
    for(int i=0;i<4;i++){
        if(!focused||!(GetAsyncKeyState(keys[i])&0x8000)){ next[i]=0; continue; }
        if(!next[i]){ act[i](); next[i]=now+350; }
        else if(now>=next[i]){ act[i](); next[i]=now+repeatMs; }
    }
}
