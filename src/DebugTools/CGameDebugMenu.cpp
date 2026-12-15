#ifdef TARGET_PC
#include "DebugTools/CGameDebugMenu.hpp"
#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Math/CQuaternion.hpp"
#include <imgui.h>
#include <stdio.h>

namespace DebugTools {

CDebugMenu& CGameDebugMenu::Cursor() {
  if (mCategory < 0)
    return mRoots[mPage];
  return mPage ? mGroups[mCategory].mCursor : mOptions;
}

int CGameDebugMenu::Count() const {
  // Each menu ends in Back or Close.
  if (mCategory < 0)
    return 1 + (mPage ? static_cast< int >(mGroups.size()) : 1);
  return 1 + (mPage ? mGroups[mCategory].mCount : mDisplayCount);
}

void CGameDebugMenu::Update(float dt) {
  if (mOpen)
    Cursor().Update(dt, Count());
}

bool CGameDebugMenu::HandleInput(const CFinalInput& input, int& step) {
  if (input.ControllerNumber() != 0)
    return false;
  if (!mOpen) {
    if (!input.DRTrigger() || !input.PStart())
      return false;
    mOpen = true;
    mCategory = -1;
    Cursor().Open();
    return true;
  }
  if (mCategory < 0 && ((mPage == 0 && input.DDPRight()) || (mPage == 1 && input.DDPLeft()))) {
    mPage = 1 - mPage;
    Cursor().Open();
    return true;
  }
  const CDebugMenu::EAction action =
      Cursor().ProcessInput(input.DDPUp() || input.DLAUp(), input.DDPDown() || input.DLADown(),
                            input.PA(), input.PB(), input.PStart());
  const int row = Cursor().GetSelection();
  if (action == CDebugMenu::kClose) {
    Close();
  } else if (action == CDebugMenu::kBack || (action == CDebugMenu::kSelect && row == Count() - 1)) {
    if (mCategory < 0)
      Close();
    else {
      mCategory = -1;
      Cursor().Open();
    }
  } else if (action == CDebugMenu::kSelect) {
    if (mCategory < 0) {
      mCategory = row;
      Cursor().Open();
    } else if (mPage == 0) {
      mDisplay[row] = !mDisplay[row];
    } else {
      step = input.DLTrigger() ? -1 : 1;
      if (input.DZ())
        step *= 10;
    }
  }
  return true;
}

bool CGameDebugMenu::BeginMenu(const char* title) const {
  ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver,
                          ImVec2(0.5f, 0.5f));
  if (!ImGui::Begin("Game Debug", 0, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoNav))
    return false;
  ImGui::Text("%s - %s", mGame, title);
  ImGui::Separator();
  return true;
}

void CGameDebugMenu::DrawHelp() const {
  if (mCategory < 0)
    ImGui::TextDisabled("%s", mPage ? "Left - Debug Menu" : "Right - Power-ups");
  else if (mPage)
    ImGui::TextDisabled("A +1   L+A -1   Z x10   B Back");
  else
    ImGui::TextDisabled("A Toggle   B Back");
}

void CGameDebugMenu::DrawRow(int index, const char* label) const {
  const CDebugMenu& cursor = mCategory < 0 ? mRoots[mPage]
                             : mPage       ? mGroups[mCategory].mCursor
                                           : mOptions;
  if (index == cursor.GetSelection())
    ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "> %s <", label);
  else
    ImGui::Text("  %s", label);
}

void CGameDebugMenu::DrawItem(int index, const char* name, int value, int maximum) const {
  char label[96];
  if (value < 0)
    snprintf(label, sizeof(label), "%s  --", name);
  else if (maximum == 1)
    snprintf(label, sizeof(label), "%s  %s", name, value ? "ON" : "OFF");
  else
    snprintf(label, sizeof(label), "%s  %d / %d", name, value, maximum);
  DrawRow(index, label);
}

void CGameDebugMenu::DrawDisplay() const {
  static const char* const names[] = {"Player", "Physics", "Camera", "Viewport",
                                      "Object Inspector"};
  if (mCategory < 0)
    DrawRow(0, "Display");
  else
    for (int i = 0; i < mDisplayCount; ++i)
      DrawItem(i, names[i], mDisplay[i], 1);
}

void CGameDebugMenu::EndMenu() { ImGui::End(); }

bool CGameDebugMenu::BeginOverlay() {
  ImGui::SetNextWindowBgAlpha(0.65f);
  return ImGui::Begin("Debug Overlay", 0,
                      ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                          ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
}

void CGameDebugMenu::EndOverlay() { ImGui::End(); }

void CGameDebugMenu::DrawVector(const char* label, const CVector3f& v) {
  ImGui::Text("%s  X % .6f  Y % .6f  Z % .6f", label, v.GetX(), v.GetY(), v.GetZ());
}

void CGameDebugMenu::DrawTransform(const char* label, const CTransform4f& xf) {
  DrawVector(label, xf.GetTranslation());
  const CQuaternion q = CQuaternion::FromMatrix(xf.GetRotation().BuildMatrix3f());
  ImGui::Text("Quaternion  W % .6f  X % .6f  Y % .6f  Z % .6f", q.GetScalar(), q.AxisX(), q.AxisY(),
              q.AxisZ());
}

void CGameDebugMenu::DrawViewport() {
  if (CGraphics::GetViewportHeight() > 0)
    ImGui::Text("Viewport  %d x %d  (%.3f)", CGraphics::GetViewportWidth(),
                CGraphics::GetViewportHeight(), CGraphics::GetViewportAspectRatio());
}

} // namespace DebugTools
#endif
