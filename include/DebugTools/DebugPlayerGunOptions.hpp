#ifndef _DEBUGTOOLS_DEBUGPLAYERGUNOPTIONS
#define _DEBUGTOOLS_DEBUGPLAYERGUNOPTIONS

inline const char* DebugChargeBeamName() { return "Charge Beam"; }
static const bool skChargeBeamDefault = true;
inline const char* DebugInfiniteComboAmmoName() { return "Infinite Combo Ammo"; }
static const bool skInfiniteComboAmmoDefault = false;
inline const char* DebugPowerupSuckDistanceName() { return "Powerup Suck Distance"; }
static const float skPowerupSuckDistanceDefault = 30.f;
inline const char* DebugRenderGunName() { return "Render Gun"; }
static const bool skRenderGunDefault = true;
static const float skPowerupSuckDistanceMax = 1024.f;

#endif
