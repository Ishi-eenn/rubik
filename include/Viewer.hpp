#pragma once

#include <vector>

#include "Explain.hpp"
#include "Move.hpp"

namespace rubik {

// 完成状態からスクランブルを再生し、続けて解法をアニメーション表示する。
// plan のステップ (タイトル・使える手・進み具合の指標) を、解法の区切りとして示す。
// pocket が true なら 2x2x2 として描く (コーナーだけ)。
// ウィンドウを閉じるとプロセスごと終了する (GLUT の仕様で戻ってこない)。
[[noreturn]] void runViewer(int* argc, char** argv,
                            const std::vector<Move>& scramble,
                            const std::vector<Move>& solution,
                            const std::vector<SolutionStep>& plan, bool pocket);

} // namespace rubik
