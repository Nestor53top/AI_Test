#include "esp.h"
#include "config.h"
#include <string>
#include <cmath>

bool WorldToScreen(const Vector3& pos, Vector2& screen, float matrix[16], int windowWidth, int windowHeight) {
    float _x = matrix[0] * pos.x + matrix[1] * pos.y + matrix[2] * pos.z + matrix[3];
    float _y = matrix[4] * pos.x + matrix[5] * pos.y + matrix[6] * pos.z + matrix[7];
    float w  = matrix[12] * pos.x + matrix[13] * pos.y + matrix[14] * pos.z + matrix[15];

    if (w < 0.01f) return false;

    float inv_w = 1.0f / w;
    _x *= inv_w;
    _y *= inv_w;

    float x = windowWidth / 2.0f;
    float y = windowHeight / 2.0f;

    x += 0.5f * _x * windowWidth + 0.5f;
    y -= 0.5f * _y * windowHeight + 0.5f;

    screen.x = x;
    screen.y = y;

    return true;
}

inline uintptr_t GetEntityByIndex(uintptr_t entityList, int index) {
    uintptr_t chunk = *(uintptr_t*)(entityList + 8 * (index >> 9) + 16);
    if (!chunk) return 0;
    return *(uintptr_t*)(chunk + 112 * (index & 0x1FF));
}

std::string ReadString(uintptr_t address) {
    if (!address) return "";
    char buffer[128] = {0};
    __try {
        memcpy(buffer, (void*)address, 127);
        buffer[127] = '\0';
    } __except(1) {
        return "";
    }
    return std::string(buffer);
}

void DrawBar(ImDrawList* drawList, ImVec2 screenHead, ImVec2 screenOrigin, float boxWidth, float boxHeight, float perc, ImU32 col, EspPos pos, float& offset_left, float& offset_right, float& offset_top, float& offset_bottom) {
    float barWidth = 4.0f;
    float barGap = 4.0f;
    
    if (pos == POS_LEFT) {
        float barLeft = (screenHead.x - boxWidth / 2) - barGap - barWidth - offset_left;
        float barRight = barLeft + barWidth;
        drawList->AddRectFilled(ImVec2(barLeft - 1, screenHead.y - 1), ImVec2(barRight + 1, screenOrigin.y + 1), IM_COL32(0, 0, 0, 200));
        float barHeight = boxHeight * perc;
        float barTop = screenOrigin.y - barHeight;
        drawList->AddRectFilled(ImVec2(barLeft, barTop), ImVec2(barRight, screenOrigin.y), col);
        offset_left += barWidth + barGap;
    } 
    else if (pos == POS_RIGHT) {
        float barLeft = (screenHead.x + boxWidth / 2) + barGap + offset_right;
        float barRight = barLeft + barWidth;
        drawList->AddRectFilled(ImVec2(barLeft - 1, screenHead.y - 1), ImVec2(barRight + 1, screenOrigin.y + 1), IM_COL32(0, 0, 0, 200));
        float barHeight = boxHeight * perc;
        float barTop = screenOrigin.y - barHeight;
        drawList->AddRectFilled(ImVec2(barLeft, barTop), ImVec2(barRight, screenOrigin.y), col);
        offset_right += barWidth + barGap;
    }
    else if (pos == POS_TOP) {
        float barHeightVal = 4.0f;
        float barBottom = screenHead.y - barGap - offset_top;
        float barTop = barBottom - barHeightVal;
        drawList->AddRectFilled(ImVec2(screenHead.x - boxWidth/2 - 1, barTop - 1), ImVec2(screenHead.x + boxWidth/2 + 1, barBottom + 1), IM_COL32(0, 0, 0, 200));
        float barWidthDraw = boxWidth * perc;
        drawList->AddRectFilled(ImVec2(screenHead.x - boxWidth/2, barTop), ImVec2(screenHead.x - boxWidth/2 + barWidthDraw, barBottom), col);
        offset_top += barHeightVal + barGap;
    }
    else if (pos == POS_BOTTOM) {
        float barHeightVal = 4.0f;
        float barTop = screenOrigin.y + barGap + offset_bottom;
        float barBottom = barTop + barHeightVal;
        drawList->AddRectFilled(ImVec2(screenHead.x - boxWidth/2 - 1, barTop - 1), ImVec2(screenHead.x + boxWidth/2 + 1, barBottom + 1), IM_COL32(0, 0, 0, 200));
        float barWidthDraw = boxWidth * perc;
        drawList->AddRectFilled(ImVec2(screenHead.x - boxWidth/2, barTop), ImVec2(screenHead.x - boxWidth/2 + barWidthDraw, barBottom), col);
        offset_bottom += barHeightVal + barGap;
    }
}

void DrawTextItem(ImDrawList* drawList, ImVec2 screenHead, ImVec2 screenOrigin, float boxWidth, float boxHeight, const char* text, ImU32 col, EspPos pos, float& offset_left, float& offset_right, float& offset_top, float& offset_bottom) {
    ImVec2 tSize = ImGui::CalcTextSize(text);
    float pad = 2.0f;
    ImVec2 drawPos;

    if (pos == POS_TOP) {
        drawPos = ImVec2(screenHead.x - tSize.x / 2.0f, screenHead.y - offset_top - tSize.y - pad);
        offset_top += tSize.y + pad;
    }
    else if (pos == POS_BOTTOM) {
        drawPos = ImVec2(screenHead.x - tSize.x / 2.0f, screenOrigin.y + offset_bottom + pad);
        offset_bottom += tSize.y + pad;
    }
    else if (pos == POS_LEFT) {
        drawPos = ImVec2(screenHead.x - boxWidth / 2.0f - offset_left - tSize.x - pad, screenHead.y + offset_left); 
        // For left/right text stacking we just move them down slightly instead of expanding width if there's multiple
        // But simply let's just stack them vertically on the left side
        offset_left += tSize.y + pad; // Using offset_left as a vertical tracker for text on the left
    }
    else if (pos == POS_RIGHT) {
        drawPos = ImVec2(screenHead.x + boxWidth / 2.0f + pad, screenHead.y + offset_right);
        offset_right += tSize.y + pad; // Vertical tracker
    }

    // Shadow
    drawList->AddText(ImVec2(drawPos.x + 1, drawPos.y + 1), IM_COL32(0,0,0,255), text);
    drawList->AddText(drawPos, col, text);
}

void RenderESP(ImDrawList* drawList, int width, int height) {
    uintptr_t clientBase = (uintptr_t)GetModuleHandleA("client.dll");
    if (!clientBase) return;

    float viewMatrix[16];
    __try { memcpy(&viewMatrix, (void*)(clientBase + offset::dwViewMatrix), sizeof(viewMatrix)); } __except(1) { return; }

    uintptr_t entityList = 0;
    __try { entityList = *(uintptr_t*)(clientBase + offset::dwEntityList); } __except(1) {}
    
    if (!entityList) return;
    if (!Config::bEspEnabled) return;

    uintptr_t localPlayerPawn = *(uintptr_t*)(clientBase + offset::dwLocalPlayerPawn);
    Vector3 localOrigin = {0,0,0};
    if (localPlayerPawn) {
        uintptr_t pLocalNode = *(uintptr_t*)(localPlayerPawn + offset::m_pGameSceneNode);
        if (pLocalNode) localOrigin = *(Vector3*)(pLocalNode + offset::m_vecAbsOrigin);
    }

    for (int i = 0; i < 64; i++) {
        __try {
            uintptr_t playerController = GetEntityByIndex(entityList, i);
            if (!playerController) continue;

            uint32_t playerPawnHandle = *(uint32_t*)(playerController + offset::m_hPlayerPawn);
            if (playerPawnHandle == 0 || playerPawnHandle == 0xFFFFFFFF) continue;

            uintptr_t pCSPlayerPawn = GetEntityByIndex(entityList, playerPawnHandle & 0x7FFF);
            if (!pCSPlayerPawn) continue;

            if (pCSPlayerPawn == localPlayerPawn) continue;

            int health = *(int*)(pCSPlayerPawn + offset::m_iHealth);
            if (health <= 0 || health > 100) continue;

            uintptr_t pGameSceneNode = *(uintptr_t*)(pCSPlayerPawn + offset::m_pGameSceneNode);
            if (!pGameSceneNode) continue;

            Vector3 origin = *(Vector3*)(pGameSceneNode + offset::m_vecAbsOrigin);
            if (origin.x == 0.0f && origin.y == 0.0f && origin.z == 0.0f) continue;
            
            Vector3 head = { origin.x, origin.y, origin.z + 72.0f }; 
            
            Vector2 screenOrigin, screenHead;
            
            if (WorldToScreen(origin, screenOrigin, viewMatrix, width, height) &&
                WorldToScreen(head, screenHead, viewMatrix, width, height)) {
                
                float boxHeight = screenOrigin.y - screenHead.y;
                float boxWidth = boxHeight / 2.0f;
                
                if (Config::bBoxFill) {
                    drawList->AddRectFilled(ImVec2(screenHead.x - boxWidth / 2, screenHead.y), 
                                            ImVec2(screenHead.x + boxWidth / 2, screenOrigin.y), 
                                            IM_COL32(0, 0, 0, 80));
                }
                
                if (Config::bEspBox) {
                    if (Config::iBoxType == 0) { // Normal
                        drawList->AddRect(ImVec2(screenHead.x - boxWidth / 2 - 1, screenHead.y - 1), 
                                          ImVec2(screenHead.x + boxWidth / 2 + 1, screenOrigin.y + 1), IM_COL32(0, 0, 0, 255));
                        drawList->AddRect(ImVec2(screenHead.x - boxWidth / 2, screenHead.y), 
                                          ImVec2(screenHead.x + boxWidth / 2, screenOrigin.y), IM_COL32(0, 255, 0, 255), 0.0f, 0, 1.5f);
                    } else if (Config::iBoxType == 1) { // Corner
                        float lineW = boxWidth * 0.25f;
                        float lineH = boxHeight * 0.20f;
                        ImU32 col = IM_COL32(0, 255, 0, 255);
                        ImU32 outline = IM_COL32(0, 0, 0, 255);
                        
                        drawList->AddLine(ImVec2(screenHead.x - boxWidth/2 - 1, screenHead.y), ImVec2(screenHead.x - boxWidth/2 + lineW + 1, screenHead.y), outline, 3.5f);
                        drawList->AddLine(ImVec2(screenHead.x - boxWidth/2, screenHead.y), ImVec2(screenHead.x - boxWidth/2, screenHead.y + lineH + 1), outline, 3.5f);
                        drawList->AddLine(ImVec2(screenHead.x + boxWidth/2, screenHead.y), ImVec2(screenHead.x + boxWidth/2 - lineW - 1, screenHead.y), outline, 3.5f);
                        drawList->AddLine(ImVec2(screenHead.x + boxWidth/2, screenHead.y), ImVec2(screenHead.x + boxWidth/2, screenHead.y + lineH + 1), outline, 3.5f);
                        drawList->AddLine(ImVec2(screenHead.x - boxWidth/2 - 1, screenOrigin.y), ImVec2(screenHead.x - boxWidth/2 + lineW + 1, screenOrigin.y), outline, 3.5f);
                        drawList->AddLine(ImVec2(screenHead.x - boxWidth/2, screenOrigin.y), ImVec2(screenHead.x - boxWidth/2, screenOrigin.y - lineH - 1), outline, 3.5f);
                        drawList->AddLine(ImVec2(screenHead.x + boxWidth/2 + 1, screenOrigin.y), ImVec2(screenHead.x + boxWidth/2 - lineW - 1, screenOrigin.y), outline, 3.5f);
                        drawList->AddLine(ImVec2(screenHead.x + boxWidth/2, screenOrigin.y), ImVec2(screenHead.x + boxWidth/2, screenOrigin.y - lineH - 1), outline, 3.5f);
                        
                        drawList->AddLine(ImVec2(screenHead.x - boxWidth/2, screenHead.y), ImVec2(screenHead.x - boxWidth/2 + lineW, screenHead.y), col, 1.5f);
                        drawList->AddLine(ImVec2(screenHead.x - boxWidth/2, screenHead.y), ImVec2(screenHead.x - boxWidth/2, screenHead.y + lineH), col, 1.5f);
                        drawList->AddLine(ImVec2(screenHead.x + boxWidth/2, screenHead.y), ImVec2(screenHead.x + boxWidth/2 - lineW, screenHead.y), col, 1.5f);
                        drawList->AddLine(ImVec2(screenHead.x + boxWidth/2, screenHead.y), ImVec2(screenHead.x + boxWidth/2, screenHead.y + lineH), col, 1.5f);
                        drawList->AddLine(ImVec2(screenHead.x - boxWidth/2, screenOrigin.y), ImVec2(screenHead.x - boxWidth/2 + lineW, screenOrigin.y), col, 1.5f);
                        drawList->AddLine(ImVec2(screenHead.x - boxWidth/2, screenOrigin.y), ImVec2(screenHead.x - boxWidth/2, screenOrigin.y - lineH), col, 1.5f);
                        drawList->AddLine(ImVec2(screenHead.x + boxWidth/2, screenOrigin.y), ImVec2(screenHead.x + boxWidth/2 - lineW, screenOrigin.y), col, 1.5f);
                        drawList->AddLine(ImVec2(screenHead.x + boxWidth/2, screenOrigin.y), ImVec2(screenHead.x + boxWidth/2, screenOrigin.y - lineH), col, 1.5f);
                    }
                }

                if (Config::bEspSnaplines) {
                    drawList->AddLine(ImVec2(width / 2.0f, height), ImVec2(screenOrigin.x, screenOrigin.y), IM_COL32(255, 255, 255, 100), 1.0f);
                }
                
                float offset_l_bar = 0.0f, offset_r_bar = 0.0f, offset_t_bar = 0.0f, offset_b_bar = 0.0f;
                float offset_l_txt = 0.0f, offset_r_txt = 0.0f, offset_t_txt = 0.0f, offset_b_txt = 0.0f;

                if (Config::bEspHealth) {
                    float hpPerc = health / 100.f;
                    ImU32 hpCol = Config::bHpGradient ? IM_COL32((int)((1.0f - hpPerc) * 255), (int)(hpPerc * 255), 0, 255) : IM_COL32(0, 255, 0, 255);
                    DrawBar(drawList, screenHead, screenOrigin, boxWidth, boxHeight, hpPerc, hpCol, Config::posHealth, offset_l_bar, offset_r_bar, offset_t_bar, offset_b_bar);
                }

                int armor = *(int*)(pCSPlayerPawn + offset::m_ArmorValue);
                if (Config::bEspArmor && armor > 0) {
                    float arPerc = (armor > 100 ? 100 : armor) / 100.f;
                    ImU32 arCol = Config::bArmorGradient ? IM_COL32(0, (int)(arPerc * 255), 255, 255) : IM_COL32(0, 150, 255, 255);
                    DrawBar(drawList, screenHead, screenOrigin, boxWidth, boxHeight, arPerc, arCol, Config::posArmor, offset_l_bar, offset_r_bar, offset_t_bar, offset_b_bar);
                }

                if (Config::bEspName) {
                    uintptr_t namePtr = *(uintptr_t*)(playerController + offset::m_sSanitizedPlayerName);
                    std::string name = ReadString(namePtr);
                    if (!name.empty()) {
                        DrawTextItem(drawList, screenHead, screenOrigin, boxWidth, boxHeight, name.c_str(), IM_COL32(255, 255, 255, 255), Config::posName, offset_l_txt, offset_r_txt, offset_t_txt, offset_b_txt);
                    }
                }

                if (Config::bEspDistance && localOrigin.x != 0) {
                    float dist = sqrt(pow(origin.x - localOrigin.x, 2) + pow(origin.y - localOrigin.y, 2) + pow(origin.z - localOrigin.z, 2)) * 0.0254f; // in meters
                    char distStr[32];
                    snprintf(distStr, sizeof(distStr), "%.1fm", dist);
                    DrawTextItem(drawList, screenHead, screenOrigin, boxWidth, boxHeight, distStr, IM_COL32(200, 200, 200, 255), Config::posDistance, offset_l_txt, offset_r_txt, offset_t_txt, offset_b_txt);
                }

                if (Config::bEspWeaponText) {
                    uintptr_t weaponServices = *(uintptr_t*)(pCSPlayerPawn + offset::m_pWeaponServices);
                    if (weaponServices) {
                        uint32_t activeWeaponHandle = *(uint32_t*)(weaponServices + offset::m_hActiveWeapon);
                        uintptr_t activeWeapon = GetEntityByIndex(entityList, activeWeaponHandle & 0x7FFF);
                        if (activeWeapon) {
                            uintptr_t entityIdentity = *(uintptr_t*)(activeWeapon + 0x10);
                            if (entityIdentity) {
                                uintptr_t designerNamePtr = *(uintptr_t*)(entityIdentity + 0x20);
                                std::string weaponName = ReadString(designerNamePtr);
                                if (weaponName.find("weapon_") != std::string::npos) weaponName = weaponName.substr(7);
                                if (!weaponName.empty()) {
                                    DrawTextItem(drawList, screenHead, screenOrigin, boxWidth, boxHeight, weaponName.c_str(), IM_COL32(255, 255, 255, 255), Config::posWeapon, offset_l_txt, offset_r_txt, offset_t_txt, offset_b_txt);
                                }
                            }
                        }
                    }
                }

                // Flags
                std::string flags = "";
                bool bIsDefusing = *(bool*)(pCSPlayerPawn + offset::m_bIsDefusing);
                bool bIsScoped = *(bool*)(pCSPlayerPawn + offset::m_bIsScoped);
                uintptr_t itemServices = *(uintptr_t*)(pCSPlayerPawn + offset::m_pItemServices);
                
                if (Config::bFlagDefusing && bIsDefusing) flags += "[D] ";
                if (Config::bFlagScoped && bIsScoped) flags += "[S] ";
                
                if (itemServices) {
                    bool bHasDefuser = *(bool*)(itemServices + offset::m_bHasDefuser);
                    bool bHasHelmet = *(bool*)(itemServices + offset::m_bHasHelmet);
                    if (Config::bFlagKit && bHasDefuser) flags += "[K] ";
                    if (Config::bFlagHelmet && bHasHelmet) flags += "[H] ";
                }

                if (!flags.empty()) {
                    DrawTextItem(drawList, screenHead, screenOrigin, boxWidth, boxHeight, flags.c_str(), IM_COL32(255, 50, 50, 255), Config::posFlags, offset_l_txt, offset_r_txt, offset_t_txt, offset_b_txt);
                }
            }
        } __except(1) {
            continue;
        }
    }
}
