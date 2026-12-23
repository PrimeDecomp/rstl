#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"
#include "Kyoto/Text/CTextExecuteBuffer.hpp"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Math/CVector2i.hpp"

#include "Kyoto/Text/CBlockInstruction.hpp"
#include "Kyoto/Text/CCharacterExtraSpaceInstruction.hpp"

#include "Kyoto/Text/CColorInstruction.hpp"
#include "Kyoto/Text/CColorOverrideInstruction.hpp"
#include "Kyoto/Text/CFontImageDef.hpp"

#include "Kyoto/Text/CFontInstruction.hpp"
#include "Kyoto/Text/CFontRenderState.hpp"
#include "Kyoto/Text/CImageInstruction.hpp"
#include "Kyoto/Text/CLineExtraSpaceInstruction.hpp"
#include "Kyoto/Text/CLineInstruction.hpp"
#include "Kyoto/Text/CLineSpacingInstruction.hpp"
#include "Kyoto/Text/CPopStateInstruction.hpp"
#include "Kyoto/Text/CPushStateInstruction.hpp"
#include "Kyoto/Text/CRemoveColorOverrideInstruction.hpp"
#include "Kyoto/Text/CTextInstruction.hpp"
#include "Kyoto/Text/CTextRenderBuffer.hpp"
#include "Kyoto/Text/CWordBreakTables.hpp"
#include "Kyoto/Text/CWordInstruction.hpp"

#include "rstl/math.hpp"

CTextExecuteBuffer::CTextExecuteBuffer()
: mCurBlock(nullptr)
, mCurLine(nullptr)
, mCurWordIt(mInstructions.end())
, mCurWordX(0)
, mCurWordY(0)
, mSpaceDistance(0)
, mImageBaseline(false) {}

void CTextExecuteBuffer::Clear() {
  mInstructions.clear();
  mState = CSaveableState();
  mCurBlock = nullptr;
  mCurLine = nullptr;
  mCurWordIt = mInstructions.end();
  mCurWordX = 0;
  mCurWordY = 0;
  mSpaceDistance = 0;
}

void CTextExecuteBuffer::BeginBlock(int x, int y, int width, int height, bool imageBaseline,
                                    ETextDirection dir, EJustification just,
                                    EVerticalJustification vjust) {
  mImageBaseline = imageBaseline;
  const rstl::ncrc_ptr< CInstruction > instruction =
      rs_new_line(81) CBlockInstruction(x, y, width, height, dir, just, vjust);
  mCurBlock = static_cast< CBlockInstruction* >(instruction.GetPtr());
  if (mState.IsFinishedLoading()) {
    mCurBlock->TestLargestFont((*mState.GetFont())->GetMonoWidth(),
                               (*mState.GetFont())->GetCarriageAdvance(),
                               (*mState.GetFont())->GetBaseLine());
  }
  Add(instruction);
  mState.GetOptions().SetTextDirection(dir);
  mState.SetJustification(just);
  mState.SetVerticalJustification(vjust);
}

void CTextExecuteBuffer::EndBlock() {
  if (mCurLine) {
    TerminateLine(
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
        true
#endif
    );
  }
  mCurLine = nullptr;
  mCurBlock = nullptr;
}

void CTextExecuteBuffer::AddFont(const TToken< CRasterFont >& font) {
  rstl::ncrc_ptr< CInstruction > instruction(rs_new_line(118) CFontInstruction(font));
  Add(instruction);
  mState.SetFont(font);
  if (font.IsLoaded()) {
    if (mCurBlock) {
      mCurBlock->TestLargestFont((*mState.GetFont())->GetMonoWidth(),
                                 (*mState.GetFont())->GetCarriageAdvance(),
                                 (*mState.GetFont())->GetBaseLine());
    }
    if (mCurLine) {
      mCurLine->TestLargestFont((*mState.GetFont())->GetMonoWidth(),
                                (*mState.GetFont())->GetCarriageAdvance(),
                                (*mState.GetFont())->GetBaseLine());
    }
  }
}

#if RSTL_VERSION >= RSTL_GM8P_00 && RSTL_VERSION < RSTL_R32J
int CFontImageDef::GetWidth() const { return GetMonoWidth(); }

int CFontImageDef::GetHeight() const { return GetMonoHeight(); }
#endif

void CTextExecuteBuffer::AddImage(const CFontImageDef& image) {
  if (!mCurLine) {
    StartNewLine();
  }
  if (mCurBlock && image.IsLoaded()) {
    const bool wrap = mState.IsWordWrapping() &&
                      mCurLine->GetWidth() + image.GetWidth() > mCurBlock->GetOutputWidth() &&
#if RSTL_VERSION < RSTL_GM8P_00
                      mCurLine->GetWordCount() > 1;
#else
                      mCurLine->GetWordCount() > 0;
#endif
    if (wrap) {
      StartNewLine();
    }
    mCurLine->TestLargestImage(image.GetMonoWidth(), image.GetHeight(), image.CalculateBaseline());
    if (mCurBlock->GetTextDirection() == kTD_Horizontal) {
      mCurLine->AddWidth(image.GetWidth());
      if (mCurLine->GetWidth() > image.GetWidth()) {
        mCurBlock->SetWidth(mCurLine->GetWidth());
      }
    }
  }
  const rstl::ncrc_ptr< CInstruction > instruction = rs_new_line(177) CImageInstruction(image);
  Add(instruction);
}

void CTextExecuteBuffer::AddColor(EColorType type, const CTextColor& color) {
  const rstl::ncrc_ptr< CInstruction > instruction =
      rs_new_line(189) CColorInstruction(type, color);
  Add(instruction);
}

void CTextExecuteBuffer::AddColorOverride(int idx, const CTextColor& color) {
  const rstl::ncrc_ptr< CInstruction > instruction =
      rs_new_line(200) CColorOverrideInstruction(idx, color);
  Add(instruction);
}

void CTextExecuteBuffer::AddRemoveColorOverride(int idx) {
  const rstl::ncrc_ptr< CInstruction > instruction =
      rs_new_line(211) CRemoveColorOverrideInstruction(idx);
  Add(instruction);
}

void CTextExecuteBuffer::AddLineSpacing(float spacing) {
  rstl::ncrc_ptr< CInstruction > instruction(rs_new_line(220) CLineSpacingInstruction(spacing));
  Add(instruction);
  mState.SetLineSpacing(spacing);
}

void CTextExecuteBuffer::AddLineExtraSpace(int space) {
  rstl::ncrc_ptr< CInstruction > instruction(rs_new_line(232) CLineExtraSpaceInstruction(space));
  Add(instruction);
  mState.SetLineExtraSpace(space);
}

#if RSTL_VERSION >= RSTL_GM8P_00
void CTextExecuteBuffer::AddCharacterExtraSpace(int spacing) {
  rstl::ncrc_ptr< CInstruction > inst(rs_new_line(244) CCharacterExtraSpaceInstruction(spacing));
  Add(inst);
  mState.GetOptions().SetCharacterExtraSpace(spacing);
}
#endif

void CTextExecuteBuffer::AddJustification(EJustification just) {
  mState.SetJustification(just);
  if (mCurLine && mCurLine->GetWidth() == 0) {
    mCurLine->SetJustification(just);
  }
}

void CTextExecuteBuffer::AddVerticalJustification(EVerticalJustification just) {
  mState.SetVerticalJustification(just);
  if (mCurLine && mCurLine->GetWidth() == 0) {
    mCurLine->SetVerticalJustification(just);
  }
}

void CTextExecuteBuffer::AddPushState() {
  rstl::ncrc_ptr< CInstruction > instruction(rs_new_line(286) CPushStateInstruction());
  Add(instruction);
  mStateStack.push_front(mState);
}

void CTextExecuteBuffer::AddPopState() {
  rstl::ncrc_ptr< CInstruction > instruction(rs_new_line(298) CPopStateInstruction());
  Add(instruction);
  RS_VERIFY_THROW_DIRECT(302, !mStateStack.empty(), false, "popping a non-existant state!");
  mState = mStateStack.front();
  mStateStack.pop_front();
  if (mCurLine->GetWidth() == 0) {
    mCurLine->SetJustification(mState.GetJustification());
    mCurLine->SetVerticalJustification(mState.GetVerticalJustification());
  }
}

void CTextExecuteBuffer::TerminateLineLTR(
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
    bool lastLine
#endif
) {
  if (mCurLine->GetY() == 0 && mState.IsFinishedLoading()) {
    mCurLine->SetHeight(
        rstl::max_val((*mState.GetFont())->GetCarriageAdvance(), mCurLine->GetHeight()));
  }
  mCurBlock->AddHeight(mCurBlock->GetVerticalJustification() == kVerticalJustification_Full
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
                               || lastLine
#endif
                           ? mCurLine->GetY()
                           : mState.GetLineExtraSpacing() +
                                 static_cast< int >(mCurLine->GetY() * mState.GetLineSpacing()));
}

void CTextExecuteBuffer::TerminateLine(
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
    bool lastLine
#endif
) {
  if (mCurBlock->GetTextDirection() == kTD_Horizontal) {
    TerminateLineLTR(
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
        lastLine
#endif
    );
  }
}

void CTextExecuteBuffer::StartNewWord() {
  rstl::ncrc_ptr< CInstruction > instruction(rs_new_line(381) CWordInstruction());
  mCurWordIt = Add(instruction);
  mCurX = 0;
  mCurY = 0;
  mCurWordX = mCurLine->GetWidth();
  mCurWordY = mCurLine->GetY();
  mCurLine->IncWords();
}

void CTextExecuteBuffer::StartNewLine() {
  if (mCurLine) {
    TerminateLine(
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
        false
#endif
    );
  }
  const rstl::ncrc_ptr< CInstruction > instruction =
      rstl::ncrc_ptr< CInstruction >(rs_new_line(404) CLineInstruction(
          0, 0, 0, mState.GetJustification(), mState.GetVerticalJustification(), mImageBaseline));
  mCurWordIt = Add(instruction);
  mCurLine = static_cast< CLineInstruction* >(instruction.GetPtr());
  mSpaceDistance = 0;
  StartNewWord();
  mCurBlock->IncLines();
}

#if !RSTL_PRIME1
CLineInstruction::CLineInstruction(int words, int width, int height, EJustification justification,
                                   EVerticalJustification verticalJustification,
                                   RSTL_KYOTO_SCALAR_PARAM_CONST bool imageBaseline)
: mWordCount(words)
, mCurX(width)
, mCurY(height)
, mLargestFontHeight(0)
, mLargestFontWidth(0)
, mLargestFontBaseline(0)
, mLargestImageHeight(0)
, mLargestImageWidth(0)
, mLargestImageBaseline(0)
, mJustification(justification)
, mVerticalJustification(verticalJustification)
, mImageBaseline(imageBaseline) {}
#endif

void CTextExecuteBuffer::MoveWordLTR() {
  mCurLine->SubWidth(mCurX + mSpaceDistance);
  if (mCurLine->GetY() > mCurWordY) {
    mCurLine->SetHeight(mCurWordY);
  }
  mSpaceDistance = 0;
  mCurLine->DecWords();
  TerminateLineLTR(
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
      false
#endif
  );
  const rstl::ncrc_ptr< CInstruction > instruction =
      rs_new_line(434) CLineInstruction(1, mCurX, mCurY, mState.GetJustification(),
                                        mState.GetVerticalJustification(), mImageBaseline);
  mCurLine = static_cast< CLineInstruction* >(instruction.GetPtr());
  mInstructions.insert(mCurWordIt, instruction);
  mInstructions.insert(mCurWordIt, rs_new_line(437) CWordInstruction());
  mCurBlock->IncLines();
}

int CTextExecuteBuffer::WrapOneLTR(const wchar_t* str, int len) {
  int rem = len;
  if (mState.IsFinishedLoading()) {
    int width, height;
    (*mState.GetFont())->GetSize(mState.GetOptions(), width, height, str, len);
    if (mState.IsWordWrapping()) {
      if (width + mCurLine->GetWidth() > mCurBlock->GetOutputWidth() &&
          mCurLine->GetWordCount() > 1 && mCurX + width < mCurBlock->GetOutputWidth()) {
        MoveWordLTR();
      }
      if (width + mCurLine->GetWidth() > mCurBlock->GetOutputWidth() && len > 1) {
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
        const int lineWidth = mCurLine->GetWidth();
        const int outputWidth = mCurBlock->GetOutputWidth();
        rem = rstl::max_val(1, rstl::min_val(len, 2 * ((outputWidth - lineWidth) /
                                                       mState.GetFont()->GetMonoWidth())));
#endif
#if RSTL_TEXT_WORD_BREAK_RANKS
        int rank = 5;
#endif
        do {
          --rem;
#if RSTL_TEXT_WORD_BREAK_RANKS
          int endRank = rem > 1 ? CWordBreakTables::GetEndRank(str[rem - 1]) : 4;
          int beginRank = CWordBreakTables::GetBeginRank(str[rem]);
          if (endRank < rank && endRank <= beginRank) {
            rank = endRank;
          } else if (beginRank < rank && beginRank <= endRank) {
            rank = endRank;
          } else {
            (*mState.GetFont())->GetSize(mState.GetOptions(), width, height, str, rem);
          }
#else
          mState.GetFont()->GetSize(mState.GetOptions(), width, height, str, rem);
#endif
        } while (width + mCurLine->GetWidth() > mCurBlock->GetOutputWidth() && rem > 1);
      }
    }
    if ((*mState.GetFont())->GetCarriageAdvance() > mCurY) {
      mCurY = (*mState.GetFont())->GetCarriageAdvance();
    }
    mCurLine->TestLargestFont((*mState.GetFont())->GetMonoWidth(),
                              (*mState.GetFont())->GetCarriageAdvance(),
                              (*mState.GetFont())->GetBaseLine());
    mCurLine->AddWidth(width);
    if (mCurLine->GetWidth() > mCurBlock->GetLineX()) {
      mCurBlock->SetWidth(mCurLine->GetWidth());
    }
    mCurX += width;

    const rstl::ncrc_ptr< CInstruction > instruction = CTextInstruction::Create(str, rem);
    Add(instruction);
    if (rem != len) {
      StartNewLine();
    }
  }
  return rem;
}

void CTextExecuteBuffer::AddStringFragment(const wchar_t* str, int len) {
  int consumed = 0;
  if (mCurBlock->GetTextDirection() == kTD_Horizontal) {
    while (consumed != len) {
      consumed += WrapOneLTR(str + consumed, len - consumed);
    }
  }
}

void CTextExecuteBuffer::AddString(const wchar_t* str, int len) {
  if (!mCurLine) {
    StartNewLine();
  }
  int wordStart = 0;
  int i = 0;
  for (; str[i] && (i < len || len == -1); ++i) {
    if (str[i] == L'\n' || str[i] == L' ') {
      AddStringFragment(str + wordStart, i - wordStart);
      wordStart = i + 1;
      if (str[i] == L'\n') {
        StartNewLine();
      } else {
        StartNewWord();
        int width = 0;
        int height = 0;
        if (mState.IsFinishedLoading()) {
          wchar_t space = L' ';
          (*mState.GetFont())->GetSize(mState.GetOptions(), width, height, &space, 1);
        }
        if (mCurBlock->GetTextDirection() == kTD_Horizontal) {
          mCurLine->AddWidth(width);
          mSpaceDistance = width;
        } else {
          mCurLine->AddHeight(height);
          mSpaceDistance = height;
        }
      }
    }
  }
  if (i > wordStart) {
    AddStringFragment(str + wordStart, i - wordStart);
  }
}

rstl::vector< CToken > CTextExecuteBuffer::GetAssets() const {
  int count = 0;
  for (
       InstList::const_iterator it = mInstructions.begin();
       it != mInstructions.end(); ++it) {
    count += (*it)->GetAssetCount();
  }
  rstl::vector< CToken > assets;
  if (count > 0) {
    assets.reserve(count);
    for (
         InstList::const_iterator it = mInstructions.begin();
         it != mInstructions.end(); ++it) {
      (*it)->GetAssets(assets);
    }
  }
  return assets;
}

CTextRenderBuffer CTextExecuteBuffer::BuildRenderBuffer() const {
  CTextRenderBuffer buffer(CTextRenderBuffer::kM_AllocTally);
  {
    CFontRenderState state;
    for (
         InstList::const_iterator it = mInstructions.begin();
         it != mInstructions.end(); ++it) {
      (*it)->Invoke(state, &buffer);
    }
  }
  buffer.SetMode(CTextRenderBuffer::kM_BufferFill);
  {
    CFontRenderState state;
    for (
         InstList::const_iterator it = mInstructions.begin();
         it != mInstructions.end(); ++it) {
      (*it)->Invoke(state, &buffer);
    }
  }
  return buffer;
}

CTextRenderBuffer CTextExecuteBuffer::BuildRenderBufferPage(InstList::const_iterator start,
                                                            InstList::const_iterator pageStart,
                                                            InstList::const_iterator pageEnd) {
  CTextRenderBuffer buffer(CTextRenderBuffer::kM_AllocTally);
  {
    CFontRenderState state;
    for (InstList::const_iterator it = start; it != pageStart; ++it) {
      (*it)->PageInvoke(state, &buffer);
    }
    for (InstList::const_iterator it = pageStart; it != pageEnd; ++it) {
      (*it)->Invoke(state, &buffer);
    }
  }
  buffer.SetMode(CTextRenderBuffer::kM_BufferFill);
  {
    CFontRenderState state;
    for (InstList::const_iterator it = start; it != pageStart; ++it) {
      (*it)->PageInvoke(state, &buffer);
    }
    for (InstList::const_iterator it = pageStart; it != pageEnd; ++it) {
      (*it)->Invoke(state, &buffer);
    }
  }
  return buffer;
}

rstl::list< CTextRenderBuffer >
CTextExecuteBuffer::BuildRenderBufferPages(const CVector2i& extent) const {
  rstl::list< CTextRenderBuffer > pages;
  InstList::const_iterator it = mInstructions.begin();
  while (it != mInstructions.end()) {
    CTextRenderBuffer buffer(CTextRenderBuffer::kM_AllocTally);
    {
      CFontRenderState state;
      for (
           InstList::const_iterator it2 = mInstructions.begin();
           it2 != mInstructions.end(); ++it2) {
        (*it2)->Invoke(state, &buffer);
      }
    }
    buffer.SetMode(CTextRenderBuffer::kM_BufferFill);
    CFontRenderState state;
    InstList::const_iterator pageEnd = it;
    bool seeking = true;
    for (
         InstList::const_iterator it2 = mInstructions.begin();
         it2 != mInstructions.end(); ++it2) {
      if (it2 == it) {
        seeking = false;
      }
      if (seeking) {
        (*it2)->PageInvoke(state, &buffer);
      } else {
        (*it2)->Invoke(state, &buffer);
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
        if (!buffer.HasSpaceAvailable(CVector2i(0, 0), extent)) {
#else
        if ((*it2)->IsLineInstruction() && state.GetY() > extent.GetY()) {
#endif
          break;
        }
        ++pageEnd;
      }
    }
    pages.push_back(BuildRenderBufferPage(mInstructions.begin(), it, pageEnd));
    it = pageEnd;
  }
  return pages;
}

