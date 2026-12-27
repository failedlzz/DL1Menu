// Every page, plus the two layouts that show them.
#pragma once
static int money=500000,coins=500000,craft=1000,page=0;

static void valueRow(const char* label,const char* button,int type,int& v){
    ImGui::PushID(button);
    if(ImGui::InputInt(label,&v,100,10000))v=v<0?0:(v>999999999?999999999:v);
    if(ImGui::Button(button))push({type,0,v,""});
    ImGui::PopID();
}
static void itemsPage(){
    static ImGuiTextFilter filter;
    Card("Item by ID  [F2]",[]{
        ImGui::InputInt("Item ID",&itemId); ImGui::SliderInt("Item qty",&itemQty,1,100);
        if(ImGui::Button("Spawn item"))spawnItem();
    });
    Card("Item list  [F4]",[]{
        picker("Item##list",itemSel,IM_ARRAYSIZE(ITEMS),filter,[](int i){return ITEMS[i].name;});
        ImGui::Text("ID: %u (uses item qty)",ITEMS[itemSel].id);
        if(ImGui::Button("Spawn list item"))spawnListItem();
        favourites(favItems,itemSel,[](int i){return ITEMS[i].name;});
    });
}
static void spawnsPage(){
    static ImGuiTextFilter filter;
    Card("Entity by name  [F3]",[]{
        ImGui::InputText("Entity name",entName,sizeof entName); ImGui::SliderInt("Entity qty",&entQty,1,100);
        if(ImGui::Button("Spawn entity"))spawnEntity();
    });
    Card("Entity list  [F5]",[]{
        picker("Entity##list",entSel,IM_ARRAYSIZE(ENTITIES),filter,[](int i){return ENTITIES[i];});
        ImGui::TextUnformatted("Uses entity qty");
        if(ImGui::Button("Spawn list entity"))spawnListEntity();
        favourites(favEnts,entSel,[](int i){return ENTITIES[i];});
    });
}
static void inventoryPage(){
    Card("Money and crafting",[]{
        if(!ecoData())ImGui::TextUnformatted("Waiting for player data...");
        else{ int* a=wallet(0x40); int* b=wallet(0x88); ImGui::Text("Current: %d money, %d Hellraid",a?*a:0,b?*b:0); }
        valueRow("Money","Set money",MONEY,money);
        valueRow("Hellraid cash","Set Hellraid cash",COINS,coins);
        valueRow("Crafting amount","Fill crafting items",CRAFT,craft);
    });
    Card("Ammo",[]{
        static int ammo=999;
        valueRow("Ammo amount","Fill ammo",AMMO,ammo);
    });
    Card("Crafting and locks",[]{ toggle("Free crafting"); toggle("No crafting waste"); toggle("Instant lockpicking"); });
    Card("Skills",[]{
        static int skill=0,amount=1000; static ULONGLONG sure=0;
        int n=skillCount(); if(!n){ ImGui::TextUnformatted("Waiting for skill data..."); return; }
        if(n>8)n=8;
        for(int i=0;i<n;i++){
            uintptr_t e=skillEntry(i); if(!e)continue;
            ImGui::PushID(i);
            if(ImGui::Button("Max"))maxSkill(i);
            ImGui::SameLine();
            char label[96]; snprintf(label,sizeof label,"%s: %u / %d XP",SKILLS[i].name,*(uint32_t*)(e+8),SKILLS[i].maxXp);
            if(ImGui::RadioButton(label,skill==i))skill=i;
            ImGui::PopID();
        }
        bool armed=GetTickCount64()<sure; // two clicks, because there's no undo
        if(ImGui::Button(armed?"Click again to max everything":"Max all",ImVec2(-1,0))){
            if(armed){ for(int i=0;i<n;i++)maxSkill(i); sure=0; }
            else sure=GetTickCount64()+3000;
        }
        ImGui::Separator();
        if(ImGui::InputInt("XP to add",&amount,100,1000))amount=amount<1?1:(amount>SKILLS[skill].maxXp?SKILLS[skill].maxXp:amount);
        if(ImGui::Button("Add to selected"))push({XP,skill,amount,""});
    });
}
static void playerPage(){
    Card("Survival",[]{ toggle("God mode"); toggle("No grabs"); toggle("Unlimited breath"); toggle("Infinite grapple"); Toggle("Unlimited stamina",&staminaOn); });
    Card("Weapons",[]{
        toggle("Unlimited ammo"); toggle("Shoot without ammo"); toggle("No recoil"); Toggle("Rapid fire",&rapidFire);
        toggle("Unbreakable melee"); toggle("Weapons in safe zones"); toggle("Weapon duplication");
        Toggle("Hold to fire",&autoFire);
        ImGui::SliderFloat("Shots per second",&fireRate,2,20,"%.0f");
        ImGui::TextWrapped("Warning: hold to fire may be broken for melee weapons.");
    });
    Card("Movement",[]{
        drawStat(speed); drawStat(jump);
        Toggle("Fly (G)",&flying);
        ImGui::SliderFloat("Fly speed",&flySpeed,0.25f,3.0f,"%.2fx");
        ImGui::TextUnformatted(flyObj?"WASD move, SPACE up, SHIFT down":"Waiting for player position...");
    });
    Card("View",[]{ Toggle("FOV changer",&fovOn); ImGui::SliderFloat("FOV",&fovValue,40,130,"%.0f deg"); });
}
static void funPage(){
    Card("Zombie size",[]{
        Toggle("Resize spawns",&scaleOn); ImGui::SliderFloat("Size",&zombieSize,0.2f,4.0f,"%.2fx");
        ImGui::TextWrapped("Only changes things you spawn while this is on.");
    });
    Card("Chaos",[]{
        Toggle("Moon gravity",&gravityOn); ImGui::SliderFloat("Gravity",&gravity,0.5f,9.8f,"%.1f");
        if(ImGui::Button("Explosion"))push({BOOM,0,1,""});
    });
}
static void teleportPage(){ Card("Saved spots",[]{ drawTeleport(); }); }
static void settingsPage(){
    Card("Menu",[]{
        Toggle("Old look",&oldLook);
        ImGui::SliderInt("Hold repeat (ms)",&repeatMs,50,1000);
        if(ImGui::Button("All cheats off",ImVec2(-1,0)))cheatsOff();
        if(ImGui::Button("Unload menu",ImVec2(-1,0)))unloading=true;
    });
    Card("On screen",[]{
        Toggle("Watermark",&showMark); Toggle("Active features list",&showList);
        ImGui::Combo("List position",&listCorner,CORNERS,IM_ARRAYSIZE(CORNERS));
    });
    Card("Hotkeys",[]{ drawBinds(); });
}

struct Page{ const char* name; void(*draw)(); };
static const Page PAGES[]={{"Items",itemsPage},{"Spawns",spawnsPage},{"Inventory",inventoryPage},{"Player",playerPage},
    {"Fun",funPage},{"Teleport",teleportPage},{"Settings",settingsPage}};

static void oldLayout(){
    ImGui::Text("Status: %s",status);
    ImGui::PushItemWidth(-130);
    if(ImGui::BeginTabBar("tabs")){
        for(auto& p:PAGES)if(ImGui::BeginTabItem(p.name)){ p.draw(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::PopItemWidth();
}
static void newLayout(){
    float bar=ImGui::GetFrameHeightWithSpacing();
    ImGui::BeginChild("side",ImVec2(140,-bar));
    for(int i=0;i<IM_ARRAYSIZE(PAGES);i++){
        bool on=page==i;
        if(!on)ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(0.10f,0.04f,0.08f,1));
        else ImGui::PushStyleColor(ImGuiCol_Button,ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered));
        if(ImGui::Button(PAGES[i].name,ImVec2(-1,36)))page=i;
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild(PAGES[page].name,ImVec2(0,-bar)); // one child per page, so each keeps its own scroll
    PAGES[page].draw();
    ImGui::EndChild();
    ImGui::Separator();
    ImGui::Text("Status: %s",status);
}
static void draw(){
    applyShape();
    ImGui::PushFont(oldLook?plainFont:niceFont);
    ImGui::SetNextWindowSize(oldLook?ImVec2(440,0):ImVec2(680,520),ImGuiCond_FirstUseEver);
    // different IDs so each look remembers its own window size
    if(ImGui::Begin(oldLook?"Lz's Internal (INSERT to hide)###old":"Lz's Internal  -  INSERT to hide###new",&menu)){
        if(oldLook)oldLayout(); else newLayout();
    }
    ImGui::End();
    ImGui::PopFont();
}
