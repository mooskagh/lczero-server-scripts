#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "absl/strings/str_cat.h"
#include "absl/time/time.h"

namespace lczero::training {

// Represents a PostgreSQL column value in TSV format for COPY FROM STDIN.
class PgValue {
 public:
  // Constructs a NULL value.
  PgValue(std::nullopt_t) : value_("\\N") {}

  // Constructs an integer value.
  PgValue(int64_t val) : value_(absl::StrCat(val)) {}

  // Constructs a floating-point value.
  PgValue(double val) : value_(absl::StrCat(val)) {}

  // Constructs a string value with proper escaping.
  PgValue(std::string_view val) : value_(EscapeString(val)) {}

  // Constructs a timestamp value in PostgreSQL TIMESTAMPTZ format.
  PgValue(absl::Time time)
      : value_(absl::FormatTime("%Y-%m-%d %H:%M:%E*S%Ez", time,
                                absl::UTCTimeZone())) {}

  // Returns the formatted value as a string.
  const std::string& value() const { return value_; }

 private:
  // Escapes special characters in a string for PostgreSQL TSV format.
  static std::string EscapeString(std::string_view input) {
    std::string result;
    result.reserve(input.size());
    for (char c : input) {
      switch (c) {
        case '\\':
          result += "\\\\";
          break;
        case '\n':
          result += "\\n";
          break;
        case '\r':
          result += "\\r";
          break;
        case '\t':
          result += "\\t";
          break;
        default:
          result += c;
      }
    }
    return result;
  }

  std::string value_;
};

}  // namespace lczero::training
