#include "utils/training_data_printer.h"

#include <absl/strings/str_format.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

#include "chess/board.h"
#include "neural/decoder.h"
#include "neural/encoder.h"
#include "trainingdata/reader.h"

namespace lczero {
namespace training {

void PrintFloatArray(const float* data, size_t size, absl::string_view name,
                     int64_t per_line) {
  per_line = std::max<int64_t>(1, per_line);
  std::cout << "  " << name << ":\n";
  for (size_t i = 0; i < size; ++i) {
    if (i % per_line == 0) {
      std::cout << "    [" << absl::StrFormat("%4zu", i) << "]: ";
    }
    std::cout << absl::StrFormat("% .6g", data[i]) << ",";
    if ((i + 1) % per_line == 0 || i + 1 == size) {
      std::cout << "\n";
    } else {
      std::cout << " ";
    }
  }
}

void PrintUint64Array(const uint64_t* data, size_t size, absl::string_view name,
                      int64_t per_line) {
  per_line = std::max<int64_t>(1, per_line);
  std::cout << "  " << name << ":\n";
  for (size_t i = 0; i < size; ++i) {
    if (i % per_line == 0) {
      std::cout << "    [" << absl::StrFormat("%3zu", i) << "]: ";
    }
    std::cout << absl::StrFormat("0x%016x", data[i]) << ",";
    if ((i + 1) % per_line == 0 || i + 1 == size) {
      std::cout << "\n";
    } else {
      std::cout << " ";
    }
  }
}

std::string DecodeInvarianceInfo(uint8_t invariance_info) {
  return absl::StrFormat(
      "flip=%d, mirror=%d, transpose=%d, best_move_proven=%d, "
      "max_length=%d, adjudicated=%d, rescorer_deleted=%d, side_to_move=%d",
      invariance_info & 0x1, (invariance_info >> 1) & 0x1,
      (invariance_info >> 2) & 0x1, (invariance_info >> 3) & 0x1,
      (invariance_info >> 4) & 0x1, (invariance_info >> 5) & 0x1,
      (invariance_info >> 6) & 0x1, (invariance_info >> 7) & 0x1);
}

std::string TrainingDataToFen(const V6TrainingData& entry) {
  InputPlanes planes = PlanesFromTrainingData(entry);
  ChessBoard board;
  int rule50 = 0;
  int gameply = 0;
  PopulateBoard(
      static_cast<pblczero::NetworkFormat::InputFormat>(entry.input_format),
      planes, &board, &rule50, &gameply);
  std::string fen = BoardToFen(board);
  fen += " " + std::to_string(rule50);
  fen += " " + std::to_string((gameply / 2) + 1);
  return fen;
}

void PrintTrainingDataEntry(const V6TrainingData& entry,
                            absl::string_view header_text,
                            int64_t /* float_per_line */,
                            int64_t /* plane_per_line */) {
  std::cout << header_text << "\n";
  std::cout << "  FEN: " << TrainingDataToFen(entry) << "\n";
  std::cout << "  version: " << entry.version << "\n";
  std::cout << "  input_format: " << entry.input_format << "\n";
  std::cout << "  castling_us_ooo: " << static_cast<int>(entry.castling_us_ooo)
            << "\n";
  std::cout << "  castling_us_oo: " << static_cast<int>(entry.castling_us_oo)
            << "\n";
  std::cout << "  castling_them_ooo: "
            << static_cast<int>(entry.castling_them_ooo) << "\n";
  std::cout << "  castling_them_oo: "
            << static_cast<int>(entry.castling_them_oo) << "\n";
  std::cout << "  side_to_move_or_enpassant: "
            << static_cast<int>(entry.side_to_move_or_enpassant) << "\n";
  std::cout << "  rule50_count: " << static_cast<int>(entry.rule50_count)
            << "\n";
  std::cout << "  invariance_info: " << static_cast<int>(entry.invariance_info)
            << " (" << DecodeInvarianceInfo(entry.invariance_info) << ")\n";
  std::cout << "  dummy: " << static_cast<int>(entry.dummy) << "\n";
  std::cout << "  root_q: " << entry.root_q << "\n";
  std::cout << "  best_q: " << entry.best_q << "\n";
  std::cout << "  root_d: " << entry.root_d << "\n";
  std::cout << "  best_d: " << entry.best_d << "\n";
  std::cout << "  root_m: " << entry.root_m << "\n";
  std::cout << "  best_m: " << entry.best_m << "\n";
  std::cout << "  plies_left: " << entry.plies_left << "\n";
  std::cout << "  result_q: " << entry.result_q << "\n";
  std::cout << "  result_d: " << entry.result_d << "\n";
  std::cout << "  played_q: " << entry.played_q << "\n";
  std::cout << "  played_d: " << entry.played_d << "\n";
  std::cout << "  played_m: " << entry.played_m << "\n";
  std::cout << "  orig_q: " << entry.orig_q << "\n";
  std::cout << "  orig_d: " << entry.orig_d << "\n";
  std::cout << "  orig_m: " << entry.orig_m << "\n";
  std::cout << "  visits: " << entry.visits << "\n";

  // Determine if black is to move for flipping moves.
  bool black_to_move = (entry.invariance_info >> 7) & 0x1;  // side_to_move bit

  // Print played_idx with decoded move.
  Move played_move = MoveFromNNIndex(entry.played_idx, 0);
  if (black_to_move) played_move.Flip();
  std::cout << "  played_idx: " << entry.played_idx << " ("
            << played_move.ToString(false) << ")\n";

  // Print best_idx with decoded move.
  Move best_move = MoveFromNNIndex(entry.best_idx, 0);
  if (black_to_move) best_move.Flip();
  std::cout << "  best_idx: " << entry.best_idx << " ("
            << best_move.ToString(false) << ")\n";

  std::cout << "  policy_kld: " << entry.policy_kld << "\n";
  std::cout << "  reserved: " << entry.reserved << "\n";
  PrintFloatArray(entry.probabilities, std::size(entry.probabilities),
                  "probabilities", 25);
  PrintUint64Array(entry.planes, std::size(entry.planes), "planes", 13);

  // Print decoded policy moves sorted by probability.
  std::vector<std::tuple<std::string, float, int>> policy_moves;
  for (size_t i = 0; i < std::size(entry.probabilities); ++i) {
    if (entry.probabilities[i] >= 0.0f) {
      Move move = MoveFromNNIndex(i, 0);
      if (black_to_move) move.Flip();
      int visit_count = static_cast<int>(
          std::round(entry.probabilities[i] * (entry.visits - 1)));
      policy_moves.emplace_back(move.ToString(false), entry.probabilities[i],
                                visit_count);
    }
  }
  std::sort(policy_moves.begin(), policy_moves.end(),
            [](const auto& a, const auto& b) {
              return std::get<1>(a) > std::get<1>(b);
            });

  std::cout << "  Policy moves:\n";
  for (const auto& [move_str, prob, visits] : policy_moves) {
    std::cout << "    " << move_str << " [" << visits << "]\n";
  }

  std::cout << std::flush;
}

}  // namespace training
}  // namespace lczero
