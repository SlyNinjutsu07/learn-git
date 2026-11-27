// Git Quest - ANSI color codes shared by the drawing code.
// Printing one of these changes the text color until kReset.

#pragma once

namespace color {
inline const char* kReset  = "\033[0m";
inline const char* kRed    = "\033[31m";
inline const char* kGreen  = "\033[32m";
inline const char* kYellow = "\033[33m";
inline const char* kCyan   = "\033[36m";
inline const char* kDim    = "\033[2m";
}  // namespace color
