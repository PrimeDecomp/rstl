#ifndef _DEBUGTOOLS_CGAMEDEBUGMENU
#define _DEBUGTOOLS_CGAMEDEBUGMENU

#include "DebugTools/CDebugMenu.hpp"
#include "Kyoto/Input/CFinalInput.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include <vector>

namespace DebugTools {

// The host supplies the game's own power-up identifiers and player state.
template < class State >
struct SItem {
  const char* mName;
  typename State::EItemType mType;
};

template < class State >
struct SCategory {
  const char* mName;
  const SItem< State >* mItems;
  int mCount;
};

class CGameDebugMenu {
public:
  template < class State, int N >
  CGameDebugMenu(const char* game, bool inspector, const SCategory< State > (&groups)[N])
  : mGame(game)
  , mOpen(false)
  , mPage(0)
  , mCategory(-1)
  , mGroups(N)
  , mDisplayCount(inspector ? kDisplayCount : kInspector) {
    for (int i = 0; i < N; ++i)
      mGroups[i].mCount = groups[i].mCount;
    mDisplay[kPlayer] = mDisplay[kPhysics] = mDisplay[kCamera] = true;
    mDisplay[kViewport] = false;
    mDisplay[kInspector] = inspector;
  }

  void Update(float dt);
  void Close() { mOpen = false; }
  bool ShowInspector() const { return mDisplay[kInspector]; }

  template < class State, int N >
  bool ProcessInput(const CFinalInput& input, State* state, const SCategory< State > (&groups)[N]) {
    int step = 0;
    if (!HandleInput(input, step))
      return false;
    if (step && state) {
      const typename State::EItemType type =
          groups[mCategory].mItems[Cursor().GetSelection()].mType;
      const int capacity = state->GetItemCapacity(type);
      const int maximum = State::GetPowerUpMaxValue(type);
      const int value = CDebugMenu::ChangeValue(capacity, maximum, step);
      state->SetPowerUp(type, value);
      if (value > capacity)
        state->IncrPickUp(type, maximum);
    }
    return true;
  }

  template < class State, int N >
  void DrawMenu(const State* state, const SCategory< State > (&groups)[N]) const {
    if (!mOpen)
      return;
    const char* title = mCategory < 0 ? (mPage ? "Power-ups" : "Debug Menu")
                        : mPage       ? groups[mCategory].mName
                                      : "Display";
    if (BeginMenu(title)) {
      DrawHelp();
      if (!mPage) {
        DrawDisplay();
      } else if (mCategory < 0) {
        for (int i = 0; i < N; ++i)
          DrawRow(i, groups[i].mName);
      } else {
        const SCategory< State >& group = groups[mCategory];
        for (int i = 0; i < group.mCount; ++i) {
          const SItem< State >& item = group.mItems[i];
          DrawItem(i, item.mName, state ? state->GetItemCapacity(item.mType) : -1,
                   State::GetPowerUpMaxValue(item.mType));
        }
      }
      DrawRow(Count() - 1, mCategory < 0 ? "Close" : "Back");
    }
    EndMenu();
  }

  template < class Player >
  void DrawOverlay(const Player& player, const CTransform4f* camera) const {
    if (!mDisplay[kPlayer] && !mDisplay[kPhysics] && !(camera && mDisplay[kCamera]) &&
        !mDisplay[kViewport])
      return;
    if (BeginOverlay()) {
      if (mDisplay[kPlayer])
        DrawTransform("Player", player.GetTransform());
      if (mDisplay[kPhysics]) {
        DrawVector("Momentum", player.GetMomentumWR());
        DrawVector("Angular momentum", player.GetAngularMomentumWR().GetVector());
        DrawVector("Velocity", player.GetVelocityWR());
        DrawVector("Angular velocity", player.GetAngularVelocityWR().GetVector());
      }
      if (mDisplay[kCamera] && camera)
        DrawTransform("Camera", *camera);
      if (mDisplay[kViewport])
        DrawViewport();
    }
    EndOverlay();
  }

private:
  enum { kPlayer, kPhysics, kCamera, kViewport, kInspector, kDisplayCount };
  const char* mGame;
  bool mOpen;
  int mPage;
  int mCategory;
  struct SGroup {
    CDebugMenu mCursor;
    int mCount;
  };
  std::vector< SGroup > mGroups;
  int mDisplayCount;
  bool mDisplay[kDisplayCount];
  CDebugMenu mRoots[2];
  CDebugMenu mOptions;

  CDebugMenu& Cursor();
  int Count() const;
  bool HandleInput(const CFinalInput& input, int& step);
  bool BeginMenu(const char* title) const;
  void DrawHelp() const;
  void DrawDisplay() const;
  void DrawRow(int index, const char* label) const;
  void DrawItem(int index, const char* name, int value, int maximum) const;
  static void EndMenu();
  static bool BeginOverlay();
  static void EndOverlay();
  static void DrawVector(const char* label, const CVector3f& vector);
  static void DrawTransform(const char* label, const CTransform4f& transform);
  static void DrawViewport();
};

} // namespace DebugTools
#endif
