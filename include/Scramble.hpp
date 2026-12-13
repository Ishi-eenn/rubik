#pragma once

#include <random>
#include <vector>

#include "Move.hpp"

namespace rubik {

// 長さ length のランダムなスクランブルを生成する。
// 無駄な並び (R R' のような同じ面の連続、R L R のような打ち消し合いになり得る
// 向かい合う面の並び) は作らないので、length がそのまま HTM の手数になる。
std::vector<Move> randomScramble(int length, std::mt19937& rng);

} // namespace rubik
