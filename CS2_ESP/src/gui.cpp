#include "gui.h"
#include "config.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <map>

ImU32 col_bg, col_border, col_accent, col_text, col_panel;

void ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(0, 0);
    style.WindowRounding = 0.0f;
    style.ChildRounding = 0.0f;
    style.FrameRounding = 0.0f;
    style.ItemSpacing = ImVec2(10, 15);
    
    style.Colors[ImGuiCol_WindowBg] = ImColor(0, 0, 0, 0);
    style.Colors[ImGuiCol_Border] = ImColor(0, 0, 0, 0);
    style.Colors[ImGuiCol_ChildBg] = ImColor(0, 0, 0, 0);

    if (Config::iTheme == 0) { // Sharp Black & Red
        col_bg = IM_COL32(10, 10, 10, 255);
        col_panel = IM_COL32(15, 15, 15, 255);
        col_border = IM_COL32(50, 0, 0, 255);
        col_accent = IM_COL32(255, 0, 0, 255);
        col_text = IM_COL32(255, 255, 255, 255);
    } 
    else if (Config::iTheme == 1) { // Metal
        col_bg = IM_COL32(30, 30, 35, 255);
        col_panel = IM_COL32(40, 40, 45, 255);
        col_border = IM_COL32(80, 80, 90, 255);
        col_accent = IM_COL32(150, 150, 160, 255);
        col_text = IM_COL32(220, 220, 225, 255);
    } 
    else if (Config::iTheme == 2) { // Glass
        col_bg = IM_COL32(5, 5, 10, 180);
        col_panel = IM_COL32(20, 20, 30, 100);
        col_border = IM_COL32(100, 100, 255, 80);
        col_accent = IM_COL32(80, 120, 255, 200);
        col_text = IM_COL32(255, 255, 255, 255);
        style.WindowRounding = 8.0f;
        style.ChildRounding = 6.0f;
    }
}

void GUI_Init() { ApplyTheme(); }

bool AnimatedCheckbox(const char* label, bool* v) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;
    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    ImGuiID id = window->GetID(label);
    ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);
    float height = 20.0f;
    float width = 40.0f;
    ImVec2 pos = window->DC.CursorPos;
    ImRect total_bb(pos, ImVec2(pos.x + width + (label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f), pos.y + height));
    ImGui::ItemSize(total_bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(total_bb, id)) return false;
    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(total_bb, id, &hovered, &held);
    if (pressed) { *v = !(*v); ImGui::MarkItemEdited(id); }
    static std::map<ImGuiID, float> anims;
    float& anim = anims[id];
    anim = ImLerp(anim, *v ? 1.0f : 0.0f, g.IO.DeltaTime * 15.0f);
    ImU32 bg = (Config::iTheme == 0) ? IM_COL32(20, 20, 20, 255) : IM_COL32(50, 50, 50, 150);
    ImU32 active = ImColor(
        (int)ImLerp((float)((bg >> IM_COL32_R_SHIFT) & 0xFF), (float)((col_accent >> IM_COL32_R_SHIFT) & 0xFF), anim),
        (int)ImLerp((float)((bg >> IM_COL32_G_SHIFT) & 0xFF), (float)((col_accent >> IM_COL32_G_SHIFT) & 0xFF), anim),
        (int)ImLerp((float)((bg >> IM_COL32_B_SHIFT) & 0xFF), (float)((col_accent >> IM_COL32_B_SHIFT) & 0xFF), anim), 255
    );
    ImRect check_bb(pos, ImVec2(pos.x + width, pos.y + height));
    float rounding = (Config::iTheme == 2) ? height * 0.5f : 0.0f;
    window->DrawList->AddRectFilled(check_bb.Min, check_bb.Max, active, rounding);
    window->DrawList->AddRect(check_bb.Min, check_bb.Max, col_border, rounding);
    float slider_offset = ImLerp(2.0f, width - height + 2.0f, anim);
    window->DrawList->AddRectFilled(ImVec2(pos.x + slider_offset, pos.y + 2.0f), ImVec2(pos.x + slider_offset + height - 4.0f, pos.y + height - 4.0f), IM_COL32(255, 255, 255, 255), rounding > 0 ? rounding - 2.0f : 0.0f);
    if (label_size.x > 0.0f) {
        ImU32 tc = hovered ? col_text : IM_COL32(150, 150, 150, 255);
        window->DrawList->AddText(ImVec2(pos.x + width + 10.0f, pos.y + (height - label_size.y) * 0.5f), tc, label);
    }
    return pressed;
}

bool AnimatedTab(const char* label, bool selected, ImVec2 size) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;
    ImGuiID id = window->GetID(label);
    ImVec2 pos = window->DC.CursorPos;
    ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
    ImGui::ItemSize(size);
    if (!ImGui::ItemAdd(bb, id)) return false;
    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);
    static std::map<ImGuiID, float> scales;
    static std::map<ImGuiID, float> hovers;
    float& scale = scales[id]; if (scale == 0.0f) scale = 1.0f;
    scale = ImLerp(scale, (held && hovered) ? 0.90f : 1.0f, ImGui::GetIO().DeltaTime * 20.0f);
    float& hover_anim = hovers[id];
    hover_anim = ImLerp(hover_anim, selected ? 1.0f : (hovered ? 0.5f : 0.0f), ImGui::GetIO().DeltaTime * 12.0f);
    ImU32 bc = ImColor((int)ImLerp((float)((col_bg >> IM_COL32_R_SHIFT) & 0xFF), (float)((col_accent >> IM_COL32_R_SHIFT) & 0xFF), hover_anim),
                       (int)ImLerp((float)((col_bg >> IM_COL32_G_SHIFT) & 0xFF), (float)((col_accent >> IM_COL32_G_SHIFT) & 0xFF), hover_anim),
                       (int)ImLerp((float)((col_bg >> IM_COL32_B_SHIFT) & 0xFF), (float)((col_accent >> IM_COL32_B_SHIFT) & 0xFF), hover_anim),
                       (int)ImLerp(0.0f, 255.0f, hover_anim));
    float rounding = (Config::iTheme == 2) ? 6.0f : 0.0f;
    window->DrawList->AddRectFilled(bb.Min, bb.Max, bc, rounding);
    ImVec2 textSize = ImGui::CalcTextSize(label);
    ImU32 tc = ImColor((int)ImLerp(150.0f, 255.0f, hover_anim), (int)ImLerp(150.0f, 255.0f, hover_anim), (int)ImLerp(150.0f, 255.0f, hover_anim), 255);
    window->DrawList->AddText(ImVec2(pos.x + (size.x - textSize.x) * 0.5f, pos.y + (size.y - textSize.y) * 0.5f), tc, label);
    return pressed;
}

bool AnimatedSubTab(const char* label, bool selected) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;
    ImGuiID id = window->GetID(label);
    ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);
    ImVec2 pos = window->DC.CursorPos;
    ImRect bb(pos, ImVec2(pos.x + label_size.x, pos.y + label_size.y + 4.0f)); 
    ImGui::ItemSize(bb);
    if (!ImGui::ItemAdd(bb, id)) return false;
    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);
    static std::map<ImGuiID, float> hovers;
    float& hover_anim = hovers[id];
    hover_anim = ImLerp(hover_anim, selected ? 1.0f : (hovered ? 0.6f : 0.0f), ImGui::GetIO().DeltaTime * 15.0f);
    ImU32 tc = ImColor((int)ImLerp(120.0f, (float)((col_accent >> IM_COL32_R_SHIFT) & 0xFF), hover_anim),
                       (int)ImLerp(120.0f, (float)((col_accent >> IM_COL32_G_SHIFT) & 0xFF), hover_anim),
                       (int)ImLerp(120.0f, (float)((col_accent >> IM_COL32_B_SHIFT) & 0xFF), hover_anim), 255);
    window->DrawList->AddText(pos, tc, label);
    if (hover_anim > 0.01f) {
        float line_width = label_size.x * hover_anim;
        float center_x = pos.x + label_size.x * 0.5f;
        window->DrawList->AddLine(ImVec2(center_x - line_width * 0.5f, pos.y + label_size.y + 2.0f), ImVec2(center_x + line_width * 0.5f, pos.y + label_size.y + 2.0f), tc, 2.0f);
    }
    return pressed;
}

void DrawPreviewText(ImDrawList* draw, const char* text, ImVec2& tl, ImVec2& tr, ImVec2& bl, ImVec2& br, EspPos pos) {
    ImVec2 tSize = ImGui::CalcTextSize(text);
    if (pos == POS_TOP) {
        draw->AddText(ImVec2(tl.x + (tr.x - tl.x)/2 - tSize.x/2, tl.y - tSize.y - 2), IM_COL32(255,255,255,255), text);
        tl.y -= tSize.y + 2; tr.y -= tSize.y + 2;
    } else if (pos == POS_BOTTOM) {
        draw->AddText(ImVec2(bl.x + (br.x - bl.x)/2 - tSize.x/2, bl.y + 2), IM_COL32(255,255,255,255), text);
        bl.y += tSize.y + 2; br.y += tSize.y + 2;
    } else if (pos == POS_LEFT) {
        draw->AddText(ImVec2(tl.x - tSize.x - 2, tl.y), IM_COL32(255,255,255,255), text);
        tl.y += tSize.y + 2; bl.y += tSize.y + 2;
    } else if (pos == POS_RIGHT) {
        draw->AddText(ImVec2(tr.x + 2, tr.y), IM_COL32(255,255,255,255), text);
        tr.y += tSize.y + 2; br.y += tSize.y + 2;
    }
}

void DrawPreviewBar(ImDrawList* draw, ImU32 col, ImVec2& tl, ImVec2& tr, ImVec2& bl, ImVec2& br, EspPos pos) {
    float bW = 4.0f;
    if (pos == POS_LEFT) {
        draw->AddRectFilled(ImVec2(tl.x - bW - 2, tl.y), ImVec2(bl.x - 2, bl.y), IM_COL32(0,0,0,255));
        draw->AddRectFilled(ImVec2(tl.x - bW - 1, tl.y + 10), ImVec2(bl.x - 3, bl.y - 1), col);
        tl.x -= (bW + 4); bl.x -= (bW + 4);
    } else if (pos == POS_RIGHT) {
        draw->AddRectFilled(ImVec2(tr.x + 2, tr.y), ImVec2(br.x + bW + 2, br.y), IM_COL32(0,0,0,255));
        draw->AddRectFilled(ImVec2(tr.x + 3, tr.y + 10), ImVec2(br.x + bW + 1, br.y - 1), col);
        tr.x += (bW + 4); br.x += (bW + 4);
    } else if (pos == POS_TOP) {
        draw->AddRectFilled(ImVec2(tl.x, tl.y - bW - 2), ImVec2(tr.x, tr.y - 2), IM_COL32(0,0,0,255));
        draw->AddRectFilled(ImVec2(tl.x + 1, tl.y - bW - 1), ImVec2(tr.x - 10, tr.y - 3), col);
        tl.y -= (bW + 4); tr.y -= (bW + 4);
    } else if (pos == POS_BOTTOM) {
        draw->AddRectFilled(ImVec2(bl.x, bl.y + 2), ImVec2(br.x, br.y + bW + 2), IM_COL32(0,0,0,255));
        draw->AddRectFilled(ImVec2(bl.x + 1, bl.y + 3), ImVec2(br.x - 10, br.y + bW + 1), col);
        bl.y += (bW + 4); br.y += (bW + 4);
    }
}

void RenderPreviewZone(ImDrawList* draw, const char* zoneName, ImRect rect, EspPos zonePos) {
    bool hovered = ImGui::IsMouseHoveringRect(rect.Min, rect.Max);
    draw->AddRectFilled(rect.Min, rect.Max, hovered ? IM_COL32(255, 255, 255, 20) : IM_COL32(255, 255, 255, 5));
    draw->AddRect(rect.Min, rect.Max, IM_COL32(255, 255, 255, 40));
    if (ImGui::BeginDragDropTargetCustom(rect, ImGui::GetID(zoneName))) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ESP_ITEM")) {
            int item_id = *(const int*)payload->Data;
            switch(item_id) {
                case 0: Config::posHealth = zonePos; break;
                case 1: Config::posArmor = zonePos; break;
                case 2: Config::posName = zonePos; break;
                case 3: Config::posWeapon = zonePos; break;
                case 4: Config::posDistance = zonePos; break;
                case 5: Config::posFlags = zonePos; break;
            }
        }
        ImGui::EndDragDropTarget();
    }
}

void DrawDraggableItem(const char* name, int id, EspPos currentPos) {
    ImGui::PushID(id);
    ImGui::Selectable(name, false, 0, ImVec2(120, 20));
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
        ImGui::SetDragDropPayload("ESP_ITEM", &id, sizeof(int));
        ImGui::Text("Moving %s...", name);
        ImGui::EndDragDropSource();
    }
    ImGui::PopID();
}

void ShowPreviewWindow() {
    if (!Config::bPreviewOpen) return;
    ImGui::SetNextWindowSize(ImVec2(450, 500), ImGuiCond_FirstUseEver);
    ImGui::Begin("ESP Preview", &Config::bPreviewOpen, ImGuiWindowFlags_NoCollapse);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    
    // Прямоугольник превью (сцена)
    draw->AddRectFilled(pos, ImVec2(pos.x + 300, pos.y + 400), IM_COL32(30, 30, 30, 255));
    
    // Зоны перетаскивания
    RenderPreviewZone(draw, "ZT", ImRect(ImVec2(pos.x + 80, pos.y + 10), ImVec2(pos.x + 220, pos.y + 60)), POS_TOP);
    RenderPreviewZone(draw, "ZB", ImRect(ImVec2(pos.x + 80, pos.y + 340), ImVec2(pos.x + 220, pos.y + 390)), POS_BOTTOM);
    RenderPreviewZone(draw, "ZL", ImRect(ImVec2(pos.x + 10, pos.y + 80), ImVec2(pos.x + 60, pos.y + 320)), POS_LEFT);
    RenderPreviewZone(draw, "ZR", ImRect(ImVec2(pos.x + 240, pos.y + 80), ImVec2(pos.x + 290, pos.y + 320)), POS_RIGHT);

    // Фейковый игрок
    ImVec2 tl(pos.x + 100, pos.y + 100), tr(pos.x + 200, pos.y + 100);
    ImVec2 bl(pos.x + 100, pos.y + 300), br(pos.x + 200, pos.y + 300);
    draw->AddRect(tl, br, col_accent, 0.f, 0, 1.5f);

    // Фейковые элементы
    if(Config::bEspHealth) DrawPreviewBar(draw, IM_COL32(0,255,0,255), tl, tr, bl, br, Config::posHealth);
    if(Config::bEspArmor) DrawPreviewBar(draw, IM_COL32(0,150,255,255), tl, tr, bl, br, Config::posArmor);
    if(Config::bEspName) DrawPreviewText(draw, "Enemy", tl, tr, bl, br, Config::posName);
    if(Config::bEspDistance) DrawPreviewText(draw, "15m", tl, tr, bl, br, Config::posDistance);
    if(Config::bEspWeaponText) DrawPreviewText(draw, "AK-47", tl, tr, bl, br, Config::posWeapon);
    if(Config::bFlagC4 || Config::bFlagHelmet) DrawPreviewText(draw, "[C4] [H]", tl, tr, bl, br, Config::posFlags);

    // Панель
    ImGui::SetCursorPos(ImVec2(320, 30));
    ImGui::BeginGroup();
    ImGui::Text("Drag to Zones:");
    ImGui::Separator();
    DrawDraggableItem("Health Bar", 0, Config::posHealth);
    DrawDraggableItem("Armor Bar", 1, Config::posArmor);
    DrawDraggableItem("Name", 2, Config::posName);
    DrawDraggableItem("Weapon", 3, Config::posWeapon);
    DrawDraggableItem("Distance", 4, Config::posDistance);
    DrawDraggableItem("Flags", 5, Config::posFlags);
    ImGui::EndGroup();
    
    ImGui::End();
}

void GUI_Render() {
    ApplyTheme();
    ImGui::GetIO().MouseDrawCursor = Config::bMenuOpen || Config::bPreviewOpen;
    if (Config::bMenuOpen || Config::bPreviewOpen) {
        ImGui::GetIO().WantCaptureMouse = true;
        ImGui::GetIO().WantCaptureKeyboard = true;
    }
    
    ShowPreviewWindow();

    if (!Config::bMenuOpen) return;

    ImGui::SetNextWindowSize(ImVec2(850, 550), ImGuiCond_FirstUseEver);
    float round = (Config::iTheme == 2) ? 8.0f : 0.0f;
    ImGui::Begin("Fox CS2 ESP", &Config::bMenuOpen, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);

    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetWindowPos();
    ImVec2 size = ImGui::GetWindowSize();

    draw->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), col_bg, round);
    draw->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), col_border, round, 0, 2.0f);

    ImGui::SetCursorPos(ImVec2(0, 0));
    ImGui::InvisibleButton("##drag", ImVec2(size.x, 60));
    if (ImGui::IsItemActive()) {
        ImVec2 delta = ImGui::GetIO().MouseDelta;
        ImGui::GetCurrentWindow()->Pos.x += delta.x;
        ImGui::GetCurrentWindow()->Pos.y += delta.y;
    }

    draw->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + 70), col_panel, round, ImDrawFlags_RoundCornersTop);
    draw->AddText(ImGui::GetFont(), 28.0f, ImVec2(pos.x + 25, pos.y + 20), col_accent, "FOX");
    draw->AddText(ImGui::GetFont(), 28.0f, ImVec2(pos.x + 80, pos.y + 20), col_text, "CS2");
    draw->AddLine(ImVec2(pos.x, pos.y + 70), ImVec2(pos.x + size.x, pos.y + 70), col_border, 2.0f);

    ImGui::SetCursorPos(ImVec2(15, 90));
    ImGui::BeginChild("Tabs", ImVec2(150, size.y - 110), false);
    static int activeTab = 0;
    if (AnimatedTab("Visuals", activeTab == 0, ImVec2(150, 45))) activeTab = 0; ImGui::Spacing();
    if (AnimatedTab("Aimbot", activeTab == 1, ImVec2(150, 45))) activeTab = 1; ImGui::Spacing();
    if (AnimatedTab("Misc", activeTab == 2, ImVec2(150, 45))) activeTab = 2; ImGui::Spacing();
    if (AnimatedTab("Settings", activeTab == 3, ImVec2(150, 45))) activeTab = 3;
    ImGui::EndChild();

    ImGui::SetCursorPos(ImVec2(180, 90));
    ImGui::BeginChild("Content", ImVec2(size.x - 195, size.y - 110), false);
    ImVec2 contentPos = ImGui::GetWindowPos();
    ImVec2 contentSize = ImGui::GetWindowSize();
    draw->AddRectFilled(contentPos, ImVec2(contentPos.x + contentSize.x, contentPos.y + contentSize.y), col_panel, round);
    draw->AddRect(contentPos, ImVec2(contentPos.x + contentSize.x, contentPos.y + contentSize.y), col_border, round);

    ImGui::SetCursorPos(ImVec2(20, 20));
    ImGui::BeginGroup();

    if (activeTab == 0) { // Visuals
        static int subTabVisuals = 0;
        ImGui::BeginGroup();
        if (AnimatedSubTab("Players", subTabVisuals == 0)) subTabVisuals = 0; ImGui::SameLine(0, 30);
        if (AnimatedSubTab("World", subTabVisuals == 1)) subTabVisuals = 1; ImGui::SameLine(0, 30);
        if (AnimatedSubTab("Colors", subTabVisuals == 2)) subTabVisuals = 2;
        ImGui::EndGroup();
        
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 20);
        draw->AddLine(ImVec2(contentPos.x + 20, ImGui::GetCursorScreenPos().y), ImVec2(contentPos.x + contentSize.x - 20, ImGui::GetCursorScreenPos().y), col_border, 1.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 20);

        if (subTabVisuals == 0) {
            if (ImGui::Button("Open ESP Preview Drag&Drop", ImVec2(250, 30))) {
                Config::bPreviewOpen = !Config::bPreviewOpen;
            }
            ImGui::Spacing();
            ImGui::Columns(2, nullptr, false);
            AnimatedCheckbox("Enable ESP Master", &Config::bEspEnabled);
            AnimatedCheckbox("Enable Box", &Config::bEspBox);
            const char* boxTypes[] = { "Default", "Corner", "3D Box" };
            ImGui::Combo("Box Type", &Config::iBoxType, boxTypes, 3);
            AnimatedCheckbox("Box Background Fill", &Config::bBoxFill);
            AnimatedCheckbox("Skeleton", &Config::bEspSkeleton);
            AnimatedCheckbox("Snaplines", &Config::bEspSnaplines);
            AnimatedCheckbox("Health Bar", &Config::bEspHealth);
            AnimatedCheckbox("  HP Gradient", &Config::bHpGradient);
            AnimatedCheckbox("Armor Bar", &Config::bEspArmor);
            AnimatedCheckbox("  Armor Gradient", &Config::bArmorGradient);
            
            ImGui::NextColumn();
            AnimatedCheckbox("Name", &Config::bEspName);
            AnimatedCheckbox("Distance", &Config::bEspDistance);
            AnimatedCheckbox("Weapon Text", &Config::bEspWeaponText);
            AnimatedCheckbox("Flag: Defusing", &Config::bFlagDefusing);
            AnimatedCheckbox("Flag: Scoped", &Config::bFlagScoped);
            AnimatedCheckbox("Flag: Has Kit", &Config::bFlagKit);
            AnimatedCheckbox("Flag: Has C4", &Config::bFlagC4);
            AnimatedCheckbox("Flag: Helmet", &Config::bFlagHelmet);
            ImGui::Columns(1);
        } else if (subTabVisuals == 1) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.55f, 1.f), "World ESP features coming soon.");
        } else if (subTabVisuals == 2) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.55f, 1.f), "Color customization coming soon.");
        }
    } 
    else if (activeTab == 1) { // Aimbot
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.55f, 1.f), "Aimbot coming soon...");
    }
    else if (activeTab == 2) { // Misc
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.55f, 1.f), "Misc features coming soon...");
    }
    else if (activeTab == 3) { // Settings
        draw->AddText(ImGui::GetFont(), 22.0f, ImGui::GetCursorScreenPos(), col_text, "Menu Settings");
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 40);
        const char* themes[] = { "Red & Black (Flat)", "Metal (Dark Gray)", "Glass (Transparent)" };
        ImGui::Combo("GUI Theme", &Config::iTheme, themes, 3);
    }

    ImGui::EndGroup();
    ImGui::EndChild();
    ImGui::End();
}
