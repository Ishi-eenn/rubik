#pragma once

#include <cstdint>
#include <vector>

#include "Move.hpp"

namespace rubik {

// Phase 2 で使う 10 手: U U2 U' D D2 D' R2 F2 L2 B2
constexpr int kNumPhase2Moves = 10;
extern const Move kPhase2Moves[kNumPhase2Moves];

// 移動表と枝刈り表。起動時に一度だけ生成する (Tables::get())。
//
// 移動表   : xxxMove[coord * 手の数 + 手] = 手を適用した後の座標
// 枝刈り表 : prunXxx[a * |B| + b] = 座標の組 (a, b) を完成状態に戻す最小手数
//            (実際の残り手数の下限として IDA* のヒューリスティックに使う)
struct Tables {
	// Phase 1 (18手)
	std::vector<uint16_t> twistMove;       // 2187  x 18
	std::vector<uint16_t> flipMove;        // 2048  x 18
	std::vector<uint16_t> sliceSortedMove; // 11880 x 18
	std::vector<uint8_t> prunSliceTwist;   // 495 x 2187
	std::vector<uint8_t> prunSliceFlip;    // 495 x 2048

	// Phase 2 (10手, kPhase2Moves の添字で引く)
	std::vector<uint16_t> cornerPermMove;  // 40320 x 10
	std::vector<uint16_t> udEdgePermMove;  // 40320 x 10
	std::vector<uint8_t> slicePermMove;    // 24    x 10
	std::vector<uint8_t> prunSliceCorner;  // 24 x 40320
	std::vector<uint8_t> prunSliceEdge;    // 24 x 40320

	static const Tables& get();

private:
	Tables();
};

} // namespace rubik
