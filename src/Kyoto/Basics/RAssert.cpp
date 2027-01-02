#include "Kyoto/Alloc/Assert.hpp"

#include "Kyoto/Basics/RAssertDolphin.hpp"
#if RSTL_KYOTO_ASSERT_POPUP
#include "Kyoto/Basics/CBasics.hpp"

#include <string.h>
#endif


// Guessed name for the two local string helpers.
static inline bool HasText(const char* text) { return text != nullptr && *text != '\0'; }

static inline const char* TextOrEmpty(const char* text) { return HasText(text) ? text : ""; }

void rs_log_assert_failure(const CCallStack* stack, const char* source, int line,
                                      const char* kind, const char* condition,
                                      const char* message) {
  rs_fatal_printf(
      "****** Assertion Failure ******\n%s(%d): %s%s%s%s%s%s\n", source, line, TextOrEmpty(kind),
      HasText(kind) ? " " : "", TextOrEmpty(condition), HasText(condition) ? "" : "",
      HasText(message) ? ">>> " : "", TextOrEmpty(message));
}

#if RSTL_KYOTO_ASSERT_POPUP
// The names, arguments and the buffer size are from the map of Prime's debug build; the bodies are
// reconstructed from what the map says they call.
typedef bool (*TDebugPopupFunc)(const char* message); // Guessed name

static TDebugPopupFunc gpDebugPopupFunc = rs_default_popup_function;

static const int kMaxMessageLength = 0xc00; // Guessed name

// Appends text as far as it fits and keeps count of the length.
void rs_add_string_part(char* buffer, int& length, const char* text) {
  const int room = kMaxMessageLength - length;
  if (room > 0) {
    strncat(buffer, text, room);
    length = strlen(buffer);
  }
}

bool rs_query_to_halt_program(const CCallStack& stack, const char* source, unsigned long line,
                              const char* kind, const char* condition, const char* message) {
  if (gpDebugPopupFunc == nullptr) {
    return true;
  }

  static char msgString[kMaxMessageLength + 2];
  msgString[0] = '\0';
  int length = 0;
  rs_add_string_part(msgString, length, HasText(kind) ? kind : "Assertion");
  rs_add_string_part(msgString, length, " failed: ");
  rs_add_string_part(msgString, length, TextOrEmpty(condition));
  rs_add_string_part(msgString, length, CBasics::Stringize("\n%s(%d)\n", source, line));
  if (HasText(message)) {
    rs_add_string_part(msgString, length, message);
    rs_add_string_part(msgString, length, "\n");
  }
  rs_add_string_part(msgString, length, TextOrEmpty(stack.GetFileAndLineText()));
  return gpDebugPopupFunc(msgString);
}
#endif
