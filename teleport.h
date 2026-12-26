#pragma once
struct Spot { char name[32]; float pos[3]; };
static std::vector<Spot> spots; static int spotSel = 0; static bool spotsDirty = false;
static float warpTo[3]; static ULONGLONG warpUntil = 0;

static bool playerReady() { uintptr_t o = flyObj; return o && readable(o + 0xBC, 12); }
static void saveSpot(const char* name) {
    if (!playerReady() || spots.size() >= 100)return;
    Spot s{}; snprintf(s.name, sizeof s.name, "%s", name);
    if (!s.name[0])snprintf(s.name, sizeof s.name, "Spot %d", (int)spots.size() + 1);
    memcpy(s.pos, (void*)(flyObj + 0xBC), sizeof s.pos);
    spots.push_back(s); spotSel = (int)spots.size() - 1; spotsDirty = true;
}
static void warpToPos(const float* p) {
    if (!playerReady())return;
    memcpy(warpTo, p, sizeof warpTo);
    warpUntil = GetTickCount64() + 700; // long enough for the area to load, hopefully
}
static void warp() { if (spotSel >= 0 && spotSel < (int)spots.size())warpToPos(spots[spotSel].pos); }

// Lifted from one of the old menus. Harran only, anywhere else is your own adventure.
static const Spot PRESETS[] = {
    {"The Tower",{271,134,86}},{"Rais",{734,131,210}},
    {"Bridge",{28,143,294}},{"Bridge (military side)",{-252,143,286}} };
static void spotLabel(char* out, size_t n, const Spot& s) { snprintf(out, n, "%s   (%.0f, %.0f, %.0f)", s.name, s.pos[0], s.pos[1], s.pos[2]); }
static void updateTeleport() { // once per frame, after fly
    if (!warpUntil)return;
    if (GetTickCount64() > warpUntil || !playerReady()) { warpUntil = 0; return; }
    memcpy((void*)(flyObj + 0xBC), warpTo, sizeof warpTo);
}
static void drawTeleport() {
    static char name[32] = ""; char label[128];
    if (!playerReady()) { ImGui::TextUnformatted("Waiting for player position..."); return; }
    const float* me = (const float*)(flyObj + 0xBC);
    ImGui::Text("You are at:  X %.1f   Y %.1f (height)   Z %.1f", me[0], me[1], me[2]);

    ImGui::SeparatorText("Preset locations");
    for (int i = 0;i < IM_ARRAYSIZE(PRESETS);i++) {
        ImGui::PushID(i);
        if (ImGui::Button("Go"))warpToPos(PRESETS[i].pos);
        ImGui::SameLine(); spotLabel(label, sizeof label, PRESETS[i]); ImGui::TextUnformatted(label);
        ImGui::PopID();
    }

    ImGui::SeparatorText("My spots");
    ImGui::InputText("Spot name", name, sizeof name);
    if (ImGui::Button("Save this spot")) { saveSpot(name); name[0] = 0; }
    if (ImGui::BeginChild("spots", ImVec2(0, 140), ImGuiChildFlags_Borders)) {
        for (int i = 0;i < (int)spots.size();i++) {
            ImGui::PushID(i); spotLabel(label, sizeof label, spots[i]);
            if (ImGui::Selectable(label, i == spotSel, ImGuiSelectableFlags_AllowDoubleClick)) {
                spotSel = i; if (ImGui::IsMouseDoubleClicked(0))warp();
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    if (ImGui::Button("Teleport"))warp();
    ImGui::SameLine();
    if (ImGui::Button("Delete spot") && spotSel >= 0 && spotSel < (int)spots.size()) {
        spots.erase(spots.begin() + spotSel); if (spotSel > 0)spotSel--; spotsDirty = true;
    }
}