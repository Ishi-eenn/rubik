#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace rubik {

// 面の順序は Kociemba の慣例に合わせる (U R F D L B)
enum class Face : uint8_t { U, R, F, D, L, B };
constexpr int kNumFaces = 6;
constexpr int kNumMoves = 18;

// Move = face * 3 + (power - 1)
//   power 1: 90度時計回り (例: R)
//   power 2: 180度        (例: R2)
//   power 3: 90度反時計回り (例: R')
using Move = uint8_t;

constexpr Move makeMove(Face f, int power) {
	return static_cast<Move>(static_cast<int>(f) * 3 + (power - 1));
}
constexpr Face moveFace(Move m) { return static_cast<Face>(m / 3); }
constexpr int movePower(Move m) { return m % 3 + 1; }
constexpr Move inverseMove(Move m) {
	return makeMove(moveFace(m), 4 - movePower(m));
}

// 空白区切りの手順をパースする。不正なトークンがあれば std::invalid_argument を投げる
std::vector<Move> parseSequence(const std::string& s);

std::string toString(Move m);
std::string toString(const std::vector<Move>& seq);

} // namespace rubik
