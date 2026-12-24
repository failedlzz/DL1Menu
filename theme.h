// Colours, shapes and the two widgets that differ between the new and old look.
#pragma once
static bool oldLook=false;
static ImFont* plainFont=nullptr; static ImFont* niceFont=nullptr; static ImFont* brandFont=nullptr;

static void pinkTheme(){
    ImGui::StyleColorsDark(); ImVec4* c=ImGui::GetStyle().Colors;
    const ImVec4 pink(1.0f,0.36f,0.68f,1),hot(1.0f,0.52f,0.78f,1),deep(0.55f,0.10f,0.34f,1),black(0.03f,0.02f,0.03f,0.96f),dim(0.16f,0.07f,0.12f,1);
    c[ImGuiCol_WindowBg]=c[ImGuiCol_PopupBg]=black; c[ImGuiCol_ChildBg]=ImVec4(0,0,0,0);
    c[ImGuiCol_Text]=ImVec4(1.0f,0.90f,0.95f,1); c[ImGuiCol_Border]=deep;
    c[ImGuiCol_TitleBg]=c[ImGuiCol_TitleBgCollapsed]=dim; c[ImGuiCol_TitleBgActive]=deep;
    c[ImGuiCol_FrameBg]=dim; c[ImGuiCol_FrameBgHovered]=ImVec4(0.30f,0.10f,0.21f,1); c[ImGuiCol_FrameBgActive]=deep;
    c[ImGuiCol_Button]=c[ImGuiCol_Header]=deep; c[ImGuiCol_ButtonHovered]=c[ImGuiCol_HeaderHovered]=ImVec4(0.80f,0.20f,0.52f,1);
    c[ImGuiCol_ButtonActive]=c[ImGuiCol_HeaderActive]=pink;
    c[ImGuiCol_CheckMark]=c[ImGuiCol_SliderGrab]=pink; c[ImGuiCol_SliderGrabActive]=hot;
    c[ImGuiCol_Separator]=deep; c[ImGuiCol_ScrollbarBg]=black; c[ImGuiCol_ScrollbarGrab]=deep;
    c[ImGuiCol_ScrollbarGrabHovered]=c[ImGuiCol_ScrollbarGrabActive]=pink;
    c[ImGuiCol_ResizeGrip]=deep; c[ImGuiCol_ResizeGripHovered]=c[ImGuiCol_ResizeGripActive]=pink;
    c[ImGuiCol_TextSelectedBg]=deep;
    c[ImGuiCol_Tab]=c[ImGuiCol_TabDimmed]=dim; c[ImGuiCol_TabHovered]=pink;
    c[ImGuiCol_TabSelected]=c[ImGuiCol_TabDimmedSelected]=deep; c[ImGuiCol_TabSelectedOverline]=hot;
    c[ImGuiCol_NavHighlight]=pink;
}

static void loadFonts(){
    ImGuiIO& io=ImGui::GetIO(); plainFont=io.Fonts->AddFontDefault();
    const char* seg="C:\\Windows\\Fonts\\segoeui.ttf";
    if(GetFileAttributesA(seg)!=INVALID_FILE_ATTRIBUTES)niceFont=io.Fonts->AddFontFromFileTTF(seg,18);
    if(!niceFont)niceFont=plainFont;
    if(niceFont!=plainFont)brandFont=io.Fonts->AddFontFromFileTTF(seg,26); // same font as the buttons, just bigger
    if(!brandFont)brandFont=niceFont;
}
static void applyShape(){
    ImGuiStyle& s=ImGui::GetStyle();
    s.WindowRounding=oldLook?10:14; s.ChildRounding=oldLook?0:10; s.PopupRounding=8;
    s.FrameRounding=s.GrabRounding=oldLook?6:8; s.TabRounding=6; s.ScrollbarRounding=8;
    s.WindowPadding=oldLook?ImVec2(14,12):ImVec2(12,12);
    s.FramePadding=oldLook?ImVec2(8,5):ImVec2(10,6);
    s.ItemSpacing=oldLook?ImVec2(8,7):ImVec2(10,9);
    s.WindowTitleAlign=ImVec2(0.5f,0.5f); s.SeparatorTextBorderSize=1;
}
// A checkbox in the old look, a slidey switch in the new one.
static bool Toggle(const char* label,bool* v){
    if(oldLook)return ImGui::Checkbox(label,v);
    float h=ImGui::GetFrameHeight()*0.8f, w=h*1.9f; ImVec2 p=ImGui::GetCursorScreenPos();
    ImGui::PushID(label);
    bool hit=ImGui::InvisibleButton("switch",ImVec2(w+8+ImGui::CalcTextSize(label,nullptr,true).x,h));
    if(hit)*v=!*v;
    bool hover=ImGui::IsItemHovered(); ImGui::PopID();
    ImDrawList* d=ImGui::GetWindowDrawList();
    d->AddRectFilled(p,ImVec2(p.x+w,p.y+h),ImGui::GetColorU32(*v?ImGuiCol_CheckMark:(hover?ImGuiCol_FrameBgHovered:ImGuiCol_FrameBg)),h/2);
    d->AddCircleFilled(ImVec2(p.x+(*v?w-h/2:h/2),p.y+h/2),h/2-3,ImGui::GetColorU32(ImGuiCol_Text));
    d->AddText(ImVec2(p.x+w+8,p.y+(h-ImGui::GetTextLineHeight())/2),ImGui::GetColorU32(ImGuiCol_Text),label,strstr(label,"##"));
    return hit;
}
// A titled box in the new look, a plain heading in the old one.
template<class F> static void Card(const char* title,F body){
    if(oldLook){ ImGui::SeparatorText(title); body(); return; }
    ImGui::PushStyleColor(ImGuiCol_ChildBg,ImVec4(0.10f,0.04f,0.08f,1));
    if(ImGui::BeginChild(title,ImVec2(0,0),ImGuiChildFlags_Borders|ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_AlwaysUseWindowPadding)){
        ImGui::TextColored(ImVec4(1.0f,0.52f,0.78f,1),"%s",title); ImGui::Separator();
        ImGui::PushItemWidth(-160); body(); ImGui::PopItemWidth();
    }
    ImGui::EndChild(); ImGui::PopStyleColor();
}
