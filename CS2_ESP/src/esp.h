#pragma once

#include <windows.h>
#include <d3d11.h>
#include <stdint.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"

// --- ХАРДКОД ОФФСЕТЫ (обновлять из cs2-dumper) ---
namespace offset {
    constexpr ptrdiff_t dwEntityList = 0x24E5590;
    constexpr ptrdiff_t dwViewMatrix = 0x2344B30;
    constexpr ptrdiff_t dwLocalPlayerPawn = 0x233F698;

    constexpr ptrdiff_t m_hPlayerPawn = 0x90C;
    constexpr ptrdiff_t m_iHealth = 0x34C;
    constexpr ptrdiff_t m_iTeamNum = 0x3EB;
    constexpr ptrdiff_t m_vOldOrigin = 0x1390;
    constexpr ptrdiff_t m_pGameSceneNode = 0x330;
    constexpr ptrdiff_t m_vecAbsOrigin = 0xC8;

    constexpr ptrdiff_t m_sSanitizedPlayerName = 0x860;
    constexpr ptrdiff_t m_ArmorValue = 0x1C7C;
    constexpr ptrdiff_t m_bIsDefusing = 0x1C52;
    constexpr ptrdiff_t m_bIsScoped = 0x1C50;
    constexpr ptrdiff_t m_pWeaponServices = 0x11E0;
    constexpr ptrdiff_t m_hActiveWeapon = 0x60;
    constexpr ptrdiff_t m_pItemServices = 0x11E8;
    constexpr ptrdiff_t m_bHasDefuser = 0x48;
    constexpr ptrdiff_t m_bHasHelmet = 0x49;
}

struct Vector3 {
    float x, y, z;
};

struct Vector2 {
    float x, y;
};

#include <string>

// Функция перевода 3D координат в 2D (экранные)
bool WorldToScreen(const Vector3& pos, Vector2& screen, float matrix[16], int windowWidth, int windowHeight);

// Основная функция отрисовки ESP
void RenderESP(ImDrawList* drawList, int windowWidth, int windowHeight);
