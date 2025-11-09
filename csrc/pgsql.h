#pragma once

#include <iostream>
#include <optional>
#include <string>
#include <string_view>

#include "absl/log/log.h"
#include "absl/strings/str_cat.h"
#include "absl/time/time.h"
#include "absl/types/span.h"

namespace lczero::training {

// Represents a PostgreSQL column value in TSV format for COPY FROM STDIN.
class PgValue {
 public:
  // Constructs a NULL value.
  PgValue(std::nullopt_t) : value_("\\N") {}

  // Constructs an integer value.
  PgValue(int val) : value_(absl::StrCat(val)) {}

  // Constructs an integer value.
  PgValue(size_t val) : value_(absl::StrCat(val)) {}

  // Constructs a floating-point value.
  PgValue(double val) : value_(absl::StrCat(val)) {}

  // Constructs a boolean value.
  PgValue(bool val) : value_(val ? "t" : "f") {}

  // Constructs a string value with proper escaping.
  PgValue(std::string_view val) : value_(EscapeString(val)) {}

  // Constructs a timestamp value in PostgreSQL TIMESTAMPTZ format.
  PgValue(absl::Time time)
      : value_(absl::FormatTime("%Y-%m-%d %H:%M:%E*S%Ez", time,
                                absl::UTCTimeZone())) {}

  // Constructs from optional value - NULL if empty, value if present.
  template <typename T>
  PgValue(std::optional<T> opt)
      : PgValue(opt.has_value() ? PgValue(*opt) : PgValue(std::nullopt)) {}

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

// Outputs PostgreSQL COPY FROM stdin commands to stdout.
class PgCopyWriter {
 public:
  // Constructs and outputs the COPY statement header.
  PgCopyWriter(std::string_view table, absl::Span<const std::string> columns)
      : num_columns_(columns.size()) {
    std::string header = absl::StrCat("COPY ", table, " (");
    for (size_t i = 0; i < columns.size(); ++i) {
      if (i > 0) absl::StrAppend(&header, ", ");
      absl::StrAppend(&header, "\"", columns[i], "\"");
    }
    absl::StrAppend(&header, ") FROM stdin;\n");
    std::cout << header;
  }

  // Outputs a row of values, tab-separated.
  void AddRow(absl::Span<const PgValue> values) {
    if (values.size() != num_columns_)
      LOG(FATAL) << "Column count mismatch: expected " << num_columns_
                 << ", got " << values.size();
    for (size_t i = 0; i < values.size(); ++i) {
      if (i > 0) std::cout << '\t';
      std::cout << values[i].value();
    }
    std::cout << '\n';
  }

  // Outputs the COPY terminator.
  ~PgCopyWriter() { std::cout << "\\.\n\n"; }

 private:
  size_t num_columns_;
};

}  // namespace lczero::training
