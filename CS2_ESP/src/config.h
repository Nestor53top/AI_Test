#pragma once

enum EspPos {
    POS_LEFT = 0,
    POS_RIGHT,
    POS_TOP,
    POS_BOTTOM
};

namespace Config {
    inline bool bMenuOpen = true;
    inline bool bPreviewOpen = false;
    inline int iTheme = 0; // 0 = Black/Red (Flat), 1 = Metal, 2 = Glass
    
    // ESP Master
    inline bool bEspEnabled = true;
    
    // Geometrics
    inline int iBoxType = 0; // 0 = Default, 1 = Corner, 2 = 3D
    inline bool bEspBox = true;
    inline bool bBoxFill = false;
    inline bool bEspSkeleton = false;
    inline bool bEspHeadDot = false;
    inline bool bEspHeadBox = false;
    inline bool bEspSnaplines = false;

    // Bars
    inline bool bEspHealth = true;
    inline bool bHpGradient = true;
    inline bool bEspArmor = false;
    inline bool bArmorGradient = true;
    inline bool bEspAmmo = false;

    // Text & Info
    inline bool bEspName = true;
    inline bool bEspDistance = false;
    inline bool bEspWeaponText = false;
    inline bool bEspWeaponIcon = false;
    inline bool bEspHealthVal = false;
    inline bool bEspArmorVal = false;
    inline bool bEspMoney = false;

    // Flags
    inline bool bFlagDefusing = false;
    inline bool bFlagScoped = false;
    inline bool bFlagFlashed = false;
    inline bool bFlagReloading = false;
    inline bool bFlagKit = false;
    inline bool bFlagC4 = false;
    inline bool bFlagHelmet = false;

    // Layout Settings (Drag & Drop)
    inline EspPos posHealth = POS_LEFT;
    inline EspPos posArmor = POS_LEFT;
    inline EspPos posAmmo = POS_BOTTOM;
    inline EspPos posName = POS_TOP;
    inline EspPos posWeapon = POS_BOTTOM;
    inline EspPos posDistance = POS_BOTTOM;
    inline EspPos posFlags = POS_RIGHT;
}
