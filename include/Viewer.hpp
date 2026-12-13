#pragma once

#include <cstddef>
#include <vector>

#include "Move.hpp"

namespace rubik {

// 完成状態からスクランブルを再生し、続けて解法をアニメーション表示する。
// 解法の先頭 phase1Length 手を Step 1 (Orient)、残りを Step 2 (Permute) として示す。
// ウィンドウを閉じるとプロセスごと終了する (GLUT の仕様で戻ってこない)。
[[noreturn]] void runViewer(int* argc, char** argv,
                            const std::vector<Move>& scramble,
                            const std::vector<Move>& solution,
                            size_t phase1Length);

} // namespace rubik
