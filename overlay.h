// On-screen bits that stay up with the menu closed: the logo and the "what's on" list.
#pragma once
static bool showMark=true,showList=true; static int listCorner=1; // 1 = top right
static const char* CORNERS[]={"Top left","Top right","Middle left","Middle right","Bottom left","Bottom right"};

// Just the name. The diamond and the sparkles have been sacked.
static void drawMark(ImDrawList* d){
    const char* text="Lz's Internal";
    d->AddText(brandFont,26,ImVec2(19,15),IM_COL32(0,0,0,180),text);
    d->AddText(brandFont,26,ImVec2(18,14),IM_COL32(255,110,180,255),text);
}
static void drawList(ImDrawList* d){
    std::vector<const char*> on;
    auto add=[&](const char* n){ for(auto* o:on)if(!strcmp(o,n))return; on.push_back(n); };
    for(auto& p:patches)if(p.on)add(p.label);
    if(rapidFire)add("Rapid fire");
    if(autoFire)add("Hold to fire");
    if(staminaOn)add("Unlimited stamina");
    if(flying)add("Fly");
    if(speed.on)add("Speed hack");
    if(jump.on)add("High jump");
    if(fovOn)add("FOV changer");
    if(scaleOn)add("Resize spawns");
    if(gravityOn)add("Moon gravity");
    if(on.empty())return;
    ImVec2 screen=ImGui::GetIO().DisplaySize; float size=18,line=24,h=line*on.size();
    bool right=listCorner%2==1;
    float y=listCorner<2?(listCorner==0&&showMark?52.0f:18.0f):(listCorner<4?(screen.y-h)/2:screen.y-h-18);
    for(auto* n:on){
        float w=niceFont->CalcTextSizeA(size,FLT_MAX,0,n).x;
        float x=right?screen.x-w-28:18;
        d->AddRectFilled(ImVec2(x,y),ImVec2(x+w+10,y+line-3),IM_COL32(18,4,12,150),4);
        float bar=right?x+w+10:x-3;
        d->AddRectFilled(ImVec2(bar,y),ImVec2(bar+3,y+line-3),IM_COL32(255,92,173,255));
        d->AddText(niceFont,size,ImVec2(x+5,y+1),IM_COL32(255,215,235,255),n);
        y+=line;
    }
}
static void drawOverlay(){
    ImDrawList* d=ImGui::GetBackgroundDrawList();
    if(showMark)drawMark(d);
    if(showList)drawList(d);
}
