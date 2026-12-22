#include "rstl/list.hpp"

#include "Kyoto/Text/CGuiTextSupport.hpp"

#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Math/CloseEnough.hpp"
#include "Kyoto/Text/CInstruction.hpp"
#include "Kyoto/Text/CRasterFont.hpp"
#include "Kyoto/Text/CTextParser.hpp"
#include "Kyoto/Text/ScreenText.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "rstl/StringExtras.hpp"
#include "rstl/math.hpp"
#include "math.h"

#if RSTL_TEXT_RENDER_BUFFER_COPY_CTOR
inline CTextRenderBuffer::CTextRenderBuffer(const CTextRenderBuffer& other)
: mMode(other.mMode)
, mFonts(other.mFonts)
, mImages(other.mImages)
, mPrimOffsets(other.mPrimOffsets)
, mBytecode(other.mBytecode)
, mBlobSize(other.mBlobSize)
, mCurBytecodeOffset(other.mCurBytecodeOffset)
, mActiveFont(other.mActiveFont)
, mActivePalette(other.mActivePalette)
, mQueuedFont(other.mQueuedFont)
, mQueuedPalette(other.mQueuedPalette)
, mPalettes(other.mPalettes)
, mNextPalette(other.mNextPalette)
, mBounds(other.mBounds)
, mBoundsDirty(other.mBoundsDirty) {}
#endif

// The members that CGuiTextSupport keeps in STextBufferState when it has one.
#if RSTL_GUI_TEXT_BUFFER_STATE
#define TEXT_BUFFER(member) mTextBufferState->member
#else
#define TEXT_BUFFER(member) member
#endif

CGuiTextProperties::CGuiTextProperties(
    bool wordWrap, EJustification justification, EVerticalJustification verticalJustification,
    const rstl::vector< rstl::pair< CAssetId, CAssetId > >* textureMap)
: mWordWrap(wordWrap)
, mJustification(justification)
, mVerticalJustification(verticalJustification)
, mTextureMap(textureMap) {}

CGuiTextSupport::CGuiTextSupport(CAssetId font, int extentX, int extentY,
                                 const CGuiTextProperties& properties, const CColor& fontColor,
                                 const CColor& outlineColor, const CColor& geometryColor,
                                 CSimplePool* pool)
: mPool(pool)
, mCurrentTimeMod900(0.f)
, mProperties(properties)
, mFontColor(fontColor)
, mOutlineColor(outlineColor)
, mGeometryColor(geometryColor)
, mImageBaseline(false)
, mExtraCharacterSpacing(0)
, mExtraLineSpacing(0)
#if RSTL_GUI_TEXT_LINE_SPACING
, mLineSpacing(0.f)
#endif
, mExtentX(extentX)
, mExtentY(extentY)
, mCurrentTime(0.f)
, mTypewriterEnabled(false)
, mCharacterFadeTime(0.1f)
, mCharacterRate(10.f)
, mFontId(font)
#if RSTL_GUI_TEXT_BUFFER_STATE
, mTextBufferState(rs_new_line(91) STextBufferState)
#else
, mBounds(CVector2i(0, 0), CVector2i(0, 0))
#endif
, mPageCounter(0)
, mMultipage(false) {
  if (mFontId != kInvalidAssetId) {
#if RSTL_GUI_TEXT_BUFFER_STATE
    mFont = pool->GetObj(SObjectTag('FONT', mFontId));
#else
    mFont = TToken< CRasterFont >(pool->GetObj(SObjectTag('FONT', mFontId)));
#endif
    mFont->Lock();
  }
}

CGuiTextSupport::~CGuiTextSupport() {}

bool CGuiTextSupport::GetIsTextSupportFinishedLoading() const {
  CheckAndRebuildRenderBuffer();
  return _GetIsTextSupportFinishedLoading();
}

bool CGuiTextSupport::_GetIsTextSupportFinishedLoading() const {
#if RSTL_GUI_TEXT_BUFFER_STATE
  STextBufferState& state = *mTextBufferState.get();
#else
  const CGuiTextSupport& state = *this;
#endif
  for (int i = 0; i < state.mAssets.size(); ++i) {
    if (!state.mAssets[i].IsLocked()) {
      state.mAssets[i].Lock();
    }
    if (!state.mAssets[i].IsLoaded()) {
      return false;
    }
  }
  if (mFont.valid()) {
    TToken< CRasterFont > font = *mFont;
    if (!font.IsLoaded()) {
      return false;
    }
    return font->IsFinishedLoading();
  }
  if (!mFont.valid() && state.mAssets.size() == 0) {
    return false;
  }
  return true;
}

void CGuiTextSupport::SetText(const rstl::string& text, bool multipage) {
  const rstl::wstring wtext = CStringExtras::ConvertToUNICODE(text);
  SetText(wtext, multipage);
}

void CGuiTextSupport::SetText(const rstl::wstring& text, bool multipage) {
  if (mText != text) {
    mPrimitiveStartTimes.clear();
    mCurrentTime = 0.f;
    mText = text;
    ClearRenderBuffer();
    mMultipage = multipage;
    mPageCounter = 0;
  }
}

void CGuiTextSupport::AddText(const rstl::wstring& text) {
  if (TEXT_BUFFER(mRenderBuffer)) {
    mPrimitiveStartTimes.reserve(mPrimitiveStartTimes.size() + 1);
    mPrimitiveStartTimes.push_back_unsafe(
        rstl::pair< float, int >(rstl::max_val(GetCurrentAnimationOverAge(), mCurrentTime),
                                 TEXT_BUFFER(mRenderBuffer)->GetNumPrimitives()));
  }
  mText.append(text);
  ClearRenderBuffer();
}

void CGuiTextSupport::SetWordWrap(bool wordWrap) {
  if (wordWrap != mProperties.mWordWrap) {
    mProperties.mWordWrap = wordWrap;
    ClearRenderBuffer();
  }
}

void CGuiTextSupport::SetImageBaseline(bool baseline) {
  if (mImageBaseline != baseline) {
    mImageBaseline = baseline;
    ClearRenderBuffer();
  }
}

void CGuiTextSupport::SetJustification(EJustification justification) {
  if (justification != mProperties.mJustification) {
    mProperties.mJustification = justification;
    ClearRenderBuffer();
  }
}

void CGuiTextSupport::SetVerticalJustification(EVerticalJustification justification) {
  if (justification != mProperties.mVerticalJustification) {
    mProperties.mVerticalJustification = justification;
    ClearRenderBuffer();
  }
}

void CGuiTextSupport::SetFontColor(const CColor& color) {
  if (!(mFontColor == color)) {
    ClearRenderBuffer();
    mFontColor = color;
  }
}

void CGuiTextSupport::SetOutlineColor(const CColor& color) {
  if (!(mOutlineColor == color)) {
    ClearRenderBuffer();
    mOutlineColor = color;
  }
}

void CGuiTextSupport::SetGeometryColor(const CColor& color) { mGeometryColor = color; }

void CGuiTextSupport::SetControlTXTRMap(
    const rstl::vector< rstl::pair< CAssetId, CAssetId > >* textureMap) {
  if (mProperties.mTextureMap != textureMap) {
    mProperties.mTextureMap = textureMap;
    ClearRenderBuffer();
  }
}

void CGuiTextSupport::Render() const {
  CheckAndRebuildRenderBuffer();
  const CTransform4f oldModel = CGraphics::GetModelMatrix();
  CGraphics::SetModelMatrix(oldModel * CTransform4f::Scale(CVector3f(1.f, 1.f, -1.f)));
  if (const CTextRenderBuffer* buffer = GetCurrentPageRenderBuffer()) {
    buffer->Render(mGeometryColor, mCurrentTimeMod900);
  }
  CGraphics::SetModelMatrix(oldModel);
}

void CGuiTextSupport::CheckAndRebuildTextBuffer() const {
#if RSTL_GUI_TEXT_BUFFER_STATE
  // Named like the member it stands for, so both layouts share the code below.
  CTextExecuteBuffer& mExecuteBuffer = mTextBufferState->mExecuteBuffer;
#endif
  mExecuteBuffer.Clear();
  mExecuteBuffer.AddWordWrapping(mProperties.mWordWrap);
  mExecuteBuffer.BeginBlock(0, 0, mExtentX, mExtentY, mImageBaseline, kTD_Horizontal,
                            mProperties.mJustification, mProperties.mVerticalJustification);
  mExecuteBuffer.AddColor(kCT_Main, mFontColor.GetRed(), mFontColor.GetGreen(),
                          mFontColor.GetBlue(), mFontColor.GetAlpha());
  mExecuteBuffer.AddColor(kCT_Outline, mOutlineColor.GetRed(), mOutlineColor.GetGreen(),
                          mOutlineColor.GetBlue(), mOutlineColor.GetAlpha());
  mExecuteBuffer.AddCharacterExtraSpace(mExtraCharacterSpacing);
  mExecuteBuffer.AddLineExtraSpace(mExtraLineSpacing);
#if RSTL_GUI_TEXT_LINE_SPACING
  if (!close_enough(mLineSpacing, 0.f)) {
    mExecuteBuffer.AddLineSpacing(mLineSpacing);
  }
#endif
  rstl::wstring text;
  if (mFontId != kInvalidAssetId) {
#if RSTL_KYOTO_ASSET_ID_CLASS
    text = rstl::wstring(CStringExtras::ConvertToUNICODE(
        CStringExtras::Format("&font=%s;", mFontId.ToHexString().c_str())));
#else
    text = rstl::wstring(
        CStringExtras::ConvertToUNICODE(rstl::string(CBasics::Stringize("&font=%8.8X;", mFontId))));
#endif
  }
  text.append(mText);
  CTextParser parser(*mPool);
  parser.ParseText(mExecuteBuffer, text.c_str(), text.size(), mProperties.mTextureMap);
  mExecuteBuffer.EndBlock();
}

typedef rstl::list< CTextRenderBuffer > CRenderPages;

static inline void InsertRenderPages(
    CRenderPages& pages, const CRenderPages::iterator& position, CRenderPages::const_iterator first,
    CRenderPages::const_iterator last) {
  for (CRenderPages::const_iterator it = first; it != last; ++it) {
    pages.insert(position, *it);
  }
}

static inline CRenderPages& AssignRenderPages(CRenderPages& destination, const CRenderPages& source) {
  if (&destination == &source) {
    return destination;
  }
  destination.clear();
  InsertRenderPages(destination, destination.end(), source.begin(), source.end());
  return destination;
}

bool CGuiTextSupport::CheckAndRebuildRenderBuffer() const {
  if ((!mMultipage && !TEXT_BUFFER(mRenderBuffer)) || (mMultipage && TEXT_BUFFER(mPages).empty())) {
    CheckAndRebuildTextBuffer();
    TEXT_BUFFER(mAssets) = TEXT_BUFFER(mExecuteBuffer).GetAssets();
    if (_GetIsTextSupportFinishedLoading()) {
      CheckAndRebuildTextBuffer();
      if (mMultipage) {
#if RSTL_GUI_TEXT_BUFFER_STATE
        mTextBufferState->mPages =
            mTextBufferState->mExecuteBuffer.BuildRenderBufferPages(CVector2i(mExtentX, mExtentY));
#else
        AssignRenderPages(mPages, mExecuteBuffer.BuildRenderBufferPages(CVector2i(mExtentX, mExtentY)));
#endif
      } else {
        TEXT_BUFFER(mRenderBuffer) = TEXT_BUFFER(mExecuteBuffer).BuildRenderBuffer();
        TEXT_BUFFER(mBounds) = TEXT_BUFFER(mRenderBuffer)->GetTextBounds();
      }
      TEXT_BUFFER(mExecuteBuffer).Clear();
    } else {
      return false;
    }
    const_cast< CGuiTextSupport* >(this)->Update(0.f);
  }
  return true;
}

void CGuiTextSupport::ClearRenderBuffer() {
  TEXT_BUFFER(mRenderBuffer).clear();
#if RSTL_GUI_TEXT_BUFFER_STATE
  mTextBufferState->mPages = rstl::list< CTextRenderBuffer >();
#else
  AssignRenderPages(mPages, CRenderPages());
#endif
}

static inline CTextRenderBuffer* GetTypewriterPage(const CGuiTextSupport& support) {
  return support.GetCurrentPageRenderBuffer();
}

void CGuiTextSupport::Update(float dt) {
  if (mTypewriterEnabled) {
    if (CTextRenderBuffer* buffer = GetTypewriterPage(*this)) {
      float characterStartTime = 0.f;
      for (int i = 0; i < buffer->GetNumPrimitives(); ++i) {
        for (int j = 0; j < mPrimitiveStartTimes.size(); ++j) {
          const rstl::pair< float, int >& start = mPrimitiveStartTimes[j];
          if (start.second < i) {
            continue;
          }
          if (start.second != i) {
            break;
          }
          characterStartTime = start.first;
          break;
        }
        CTextRenderBuffer::Primitive primitive = buffer->GetPrimitive(i);
        float alpha = rstl::min_val(
            1.f, rstl::max_val(0.f, (mCurrentTime - characterStartTime) / mCharacterFadeTime));
        characterStartTime += 1.f / mCharacterRate;
        CColor color(primitive.mColor);
        color.SetAlpha(alpha);
        primitive.mColor = color.GetColor_u32();
        buffer->SetPrimitive(primitive, i);
      }
    }
    mCurrentTime += dt;
  }
  mCurrentTimeMod900 = fmod(mCurrentTimeMod900 + dt, 900.0);
}

void CGuiTextSupport::SetTypeWriteEffectOptions(bool enable, float fadeTime, float rate) {
  mTypewriterEnabled = enable;
  mCharacterFadeTime = rstl::max_val(fadeTime, 0.0001f);
  mCharacterRate = rstl::max_val(rate, 1.f);
}

float CGuiTextSupport::GetTotalAnimationTime() const {
  if (const CTextRenderBuffer* buffer = GetCurrentPageRenderBuffer()) {
    if (mTypewriterEnabled) {
      return buffer->GetNumPrimitives() / mCharacterRate;
    }
  }
  return 0.f;
}

float CGuiTextSupport::GetNumCharactersPrinted() const {
  if (const CTextRenderBuffer* buffer = GetCurrentPageRenderBuffer()) {
    if (mTypewriterEnabled) {
      return rstl::min_val(float(buffer->GetNumPrimitives()), mCurrentTime * mCharacterRate);
    }
  }
  return 0.f;
}

float CGuiTextSupport::GetNumCharsTotal() const {
  if (const CTextRenderBuffer* buffer = GetCurrentPageRenderBuffer()) {
    if (mTypewriterEnabled) {
      return buffer->GetNumPrimitives();
    }
  }
  return 0.f;
}

float CGuiTextSupport::GetCurrentAnimationOverAge() const {
  float time = 0.f;
  if (const CTextRenderBuffer* buffer = GetCurrentPageRenderBuffer()) {
    if (mTypewriterEnabled) {
      if (!mPrimitiveStartTimes.empty()) {
        const rstl::pair< float, int >& last = mPrimitiveStartTimes.back();
        time = rstl::max_val(time, (buffer->GetNumPrimitives() - last.second) / mCharacterRate +
                                       last.first);
      } else {
        time = rstl::max_val(time, buffer->GetNumPrimitives() / mCharacterRate);
      }
    }
  }
  return time;
}

int CGuiTextSupport::GetTotalPageCount() {
  if (CheckAndRebuildRenderBuffer()) {
    return TEXT_BUFFER(mPages).size();
  }
  return -1;
}

void CGuiTextSupport::SetPage(int page) {
  mPageCounter = page;
  mPrimitiveStartTimes.clear();
  mCurrentTime = 0.f;
}

CTextRenderBuffer* CGuiTextSupport::GetCurrentPageRenderBuffer() const {
#if RSTL_GUI_TEXT_BUFFER_STATE
  STextBufferState& state = *mTextBufferState.get();
#else
  const CGuiTextSupport& state = *this;
#endif
  if (state.mRenderBuffer && !mMultipage) {
    return state.mRenderBuffer.get_ptr();
  }
  if (mMultipage && state.mPages.size() > mPageCounter) {
    int i = 0;
    for (rstl::list< CTextRenderBuffer >::iterator it = state.mPages.begin();; ++it, ++i) {
      if (i == mPageCounter) {
        return &*it;
      }
    }
  }
  return nullptr;
}

const rstl::pair< CVector2i, CVector2i >& CGuiTextSupport::GetBounds() {
  CheckAndRebuildRenderBuffer();
  return TEXT_BUFFER(mBounds);
}

#if RSTL_GUI_TEXT_BUFFER_STATE
void ScreenText::DrawExecuteBuffer(const CTextExecuteBuffer& buffer) {
  CViewport viewport = CGraphics::GetViewport();
  const float top = CCast::LtoF(viewport.mTop);
  const float bottom = CCast::LtoF(viewport.mTop + viewport.mHeight);
  CGraphics::SetViewPointMatrix(CTransform4f::Identity());
  const int& left = viewport.mLeft;
  const int right = viewport.mLeft + viewport.mWidth;
  CGraphics::SetOrtho(left, right, bottom, top, -4096.f, 4096.f);
  CGraphics::SetBlendMode(kBM_Blend, kBF_SrcAlpha, kBF_InvSrcAlpha, kLO_Clear);
  CGraphics::SetCullMode(kCM_None);
  CGraphics::SetDepthWriteMode(true, kE_Always, false);
  CGraphics::SetAlphaCompare(kAF_Always, 0, kAO_And, kAF_Always, 0);

  const CTransform4f transform =
      CTransform4f::FromColumns(CVector3f::Right(), CVector3f::Forward(), CVector3f::Down(),
                                CVector3f(0.f, 0.f, static_cast< float >(viewport.mHeight)));
  CGraphics::SetModelMatrix(transform);

  buffer.BuildRenderBuffer().Render(CColor::White(), 0.f);
  CGraphics::SetCullMode(kCM_Front);
}
#else
void ScreenText::DrawExecuteBuffer(const CTextExecuteBuffer& buffer) {
  const CViewport& current = CGraphics::GetViewport();
  const CViewport viewport = current;
  const float top = static_cast< float >(current.mTop);
  const float bottom = static_cast< float >(current.mTop + current.mHeight);
  const int height = current.mHeight;
  CGraphics::SetViewPointMatrix(CTransform4f::Identity());
  CGraphics::SetOrtho(static_cast< float >(viewport.mLeft),
                      static_cast< float >(viewport.mLeft + viewport.mWidth),
                      bottom, top, -4096.f, 4096.f);
  CGraphics::SetBlendMode(kBM_Blend, kBF_SrcAlpha, kBF_InvSrcAlpha, kLO_Clear);
  CGraphics::SetCullMode(kCM_None);
  CGraphics::SetDepthWriteMode(true, kE_Always, false);
  CGraphics::SetAlphaCompare(kAF_Always, 0, kAO_And, kAF_Always, 0);

  const CTransform4f transform =
      CTransform4f::FromColumns(CVector3f::Right(), CVector3f::Forward(), CVector3f::Down(),
                                CVector3f(0.f, 0.f, static_cast< float >(height)));
  CGraphics::SetModelMatrix(transform);

  buffer.BuildRenderBuffer().Render(CColor::White(), 0.f);
  CGraphics::SetCullMode(kCM_Front);
}
#endif

void ScreenText::DrawString(const rstl::string& text, int x, int y,
                            const TToken< CRasterFont >& font) {
  const CViewport viewport = CGraphics::GetViewport();
  CTextExecuteBuffer buffer;
  buffer.AddWordWrapping(true);
  buffer.BeginBlock(x, y, viewport.mWidth - x, viewport.mHeight - y, false, kTD_Horizontal,
                    kJustification_Left, kVerticalJustification_Center);

  {
    const TToken< CRasterFont > fontCopy = font;
    buffer.AddFont(fontCopy);
  }
  buffer.AddString(CStringExtras::ConvertToUNICODE(text));
  buffer.EndBlock();
  DrawExecuteBuffer(buffer);
}

void ScreenText::DrawString(const rstl::string& text, int x, int y,
                            const TToken< CRasterFont >& font, const CColor& color, bool shadow) {
  DrawString(CStringExtras::ConvertToUNICODE(text), x, y, font, color, shadow);
}

static inline void DrawStringPass(const rstl::wstring& text, int x, int y, const CViewport& viewport,
                                  bool shadow, const TToken< CRasterFont >& font, const CColor& color) {
  CTextExecuteBuffer buffer;
  buffer.AddWordWrapping(true);
  const int offset = shadow ? 1 : 0;
  buffer.BeginBlock(x + offset, y + offset, viewport.mWidth - x, viewport.mHeight - y,
                    false, kTD_Horizontal, kJustification_Left, kVerticalJustification_Center);
  if (!shadow) {
    buffer.AddColor(kCT_Main, CTextColor(color.GetRedu8(), color.GetGreenu8(), color.GetBlueu8(),
                                         color.GetAlphau8()));
  } else {
    buffer.AddColor(kCT_Main, CTextColor(0, 0, 0, 255));
  }
  {
    const TToken< CRasterFont > fontCopy = font;
    buffer.AddFont(fontCopy);
  }
  buffer.AddString(text);
  buffer.EndBlock();
  ScreenText::DrawExecuteBuffer(buffer);
}

void ScreenText::DrawString(const rstl::wstring& text, int x, int y,
                            const TToken< CRasterFont >& font, const CColor& color, bool shadow) {
  const CViewport viewport = CGraphics::GetViewport();
  if (shadow) {
    DrawStringPass(text, x, y, viewport, true, font, color);
  }
  DrawStringPass(text, x, y, viewport, false, font, color);
}
