// Shared helpers for the DiligentCore fuzz harnesses (savantenvs mayhem layer).
#pragma once
#include "DebugOutput.h"
namespace fuzz
{
// Diligent's default callback prints every parse error to stdout; silence it so the
// fuzzer is not I/O bound. Process-global, set once, never changed by an input.
inline void DILIGENT_CALL_TYPE QuietCallback(Diligent::DEBUG_MESSAGE_SEVERITY, const Diligent::Char*, const Diligent::Char*, const Diligent::Char*, int) {}
inline void Init() { Diligent::SetDebugMessageCallback(QuietCallback); }
} // namespace fuzz
