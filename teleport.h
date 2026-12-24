// Saved teleport spots. The "proper" teleport never worked, so this borrows fly's trick:
// keep writing the position until the game gives up arguing.
#pragma once
struct Spot{ char name[32]; float pos[3]; };
static std::vector<Spot> spots; static int spotSel=0; static bool spotsDirty=false;
static float warpTo[3]; static ULONGLONG warpUntil=0;

static bool playerReady(){ uintptr_t o=flyObj; return o&&readable(o+0xBC,12); }
static void saveSpot(const char* name){
    if(!playerReady()||spots.size()>=100)return;
    Spot s{}; snprintf(s.name,sizeof s.name,"%s",name);
    if(!s.name[0])snprintf(s.name,sizeof s.name,"Spot %d",(int)spots.size()+1);
    memcpy(s.pos,(void*)(flyObj+0xBC),sizeof s.pos);
    spots.push_back(s); spotSel=(int)spots.size()-1; spotsDirty=true;
}
static void warp(){
    if(spotSel<0||spotSel>=(int)spots.size())return;
    memcpy(warpTo,spots[spotSel].pos,sizeof warpTo);
    warpUntil=GetTickCount64()+700; // long enough for the area to load, hopefully
}
static void updateTeleport(){ // once per frame, after fly
    if(!warpUntil)return;
    if(GetTickCount64()>warpUntil||!playerReady()){ warpUntil=0; return; }
    memcpy((void*)(flyObj+0xBC),warpTo,sizeof warpTo);
}
static void drawTeleport(){
    static char name[32]="";
    if(!playerReady()){ ImGui::TextUnformatted("Waiting for player position..."); return; }
    ImGui::InputText("Spot name",name,sizeof name);
    if(ImGui::Button("Save this spot")){ saveSpot(name); name[0]=0; }
    if(ImGui::BeginChild("spots",ImVec2(0,160),ImGuiChildFlags_Borders)){
        for(int i=0;i<(int)spots.size();i++){
            ImGui::PushID(i);
            if(ImGui::Selectable(spots[i].name,i==spotSel,ImGuiSelectableFlags_AllowDoubleClick)){
                spotSel=i; if(ImGui::IsMouseDoubleClicked(0))warp(); }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    if(ImGui::Button("Teleport"))warp();
    ImGui::SameLine();
    if(ImGui::Button("Delete spot")&&spotSel>=0&&spotSel<(int)spots.size()){
        spots.erase(spots.begin()+spotSel); if(spotSel>0)spotSel--; spotsDirty=true; }
}
