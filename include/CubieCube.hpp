#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "Move.hpp"

namespace rubik {

// コーナーの「位置」と「ピース」の名前（どちらも同じ番号で表す）
enum Corner : uint8_t { URF, UFL, ULB, UBR, DFR, DLF, DBL, DRB };
constexpr int kNumCorners = 8;

// エッジの「位置」と「ピース」の名前
enum Edge : uint8_t { UR, UF, UL, UB, DR, DF, DL, DB, FR, FL, BL, BR };
constexpr int kNumEdges = 12;

// キュービー単位でのキューブ表現。
//
//   cp[i] : 位置 i にあるコーナーピースの番号
//   co[i] : 位置 i にあるコーナーのひねり (0..2)
//           ピースの U/D 色のステッカーが、位置の U/D 面から何回時計回りにずれているか
//   ep[i] : 位置 i にあるエッジピースの番号
//   eo[i] : 位置 i にあるエッジの反転 (0..1)
//
// センターは動かない（M/E/S や x/y/z が禁止されているため）ので保持しない。
struct CubieCube {
	std::array<uint8_t, kNumCorners> cp;
	std::array<uint8_t, kNumCorners> co;
	std::array<uint8_t, kNumEdges> ep;
	std::array<uint8_t, kNumEdges> eo;

	static CubieCube solved();

	// 置換の合成: (*this の後に b を適用した状態)
	CubieCube operator*(const CubieCube& b) const;
	bool operator==(const CubieCube& o) const;
	bool operator!=(const CubieCube& o) const { return !(*this == o); }

	void apply(Move m);
	void apply(const std::vector<Move>& seq);

	bool isSolved() const;

	// 物理的に到達可能な状態か
	// (ひねりの和 ≡ 0 mod 3, 反転の和 ≡ 0 mod 2, コーナーとエッジの置換パリティが一致)
	bool isValid() const;

	int cornerParity() const;
	int edgeParity() const;
};

// 18 手それぞれを solved に適用した状態（= 手そのものを表す置換）
const CubieCube& moveCube(Move m);

} // namespace rubik
