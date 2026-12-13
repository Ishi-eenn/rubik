#include "Tables.hpp"

#include "Coord.hpp"
#include "CubieCube.hpp"

namespace rubik {

const Move kPhase2Moves[kNumPhase2Moves] = {
	makeMove(Face::U, 1), makeMove(Face::U, 2), makeMove(Face::U, 3),
	makeMove(Face::D, 1), makeMove(Face::D, 2), makeMove(Face::D, 3),
	makeMove(Face::R, 2), makeMove(Face::F, 2), makeMove(Face::L, 2),
	makeMove(Face::B, 2),
};

namespace {

// 座標 i を持つ代表キューブを作り、各手を適用して座標を読み直す
template <class T, class Get, class Set>
std::vector<T> buildMoveTable(int n, const Move* moves, int numMoves, Get get,
                              Set set) {
	std::vector<T> table(static_cast<size_t>(n) * numMoves);
	for (int i = 0; i < n; ++i) {
		CubieCube c = CubieCube::solved();
		set(c, i);
		for (int k = 0; k < numMoves; ++k)
			table[static_cast<size_t>(i) * numMoves + k] =
			    static_cast<T>(get(c * moveCube(moves[k])));
	}
	return table;
}

// 完成状態 (0, 0) からの幅優先探索で、座標の組ごとの最小手数を求める
template <class T1, class T2>
std::vector<uint8_t> buildPruneTable(int n1, int n2, const std::vector<T1>& mt1,
                                     const std::vector<T2>& mt2, int numMoves) {
	const size_t size = static_cast<size_t>(n1) * n2;
	std::vector<uint8_t> dist(size, 0xFF);
	std::vector<uint32_t> queue;
	queue.reserve(size);
	dist[0] = 0;
	queue.push_back(0);
	for (size_t head = 0; head < queue.size(); ++head) {
		const uint32_t idx = queue[head];
		const int a = static_cast<int>(idx / n2);
		const int b = static_cast<int>(idx % n2);
		const uint8_t nd = static_cast<uint8_t>(dist[idx] + 1);
		for (int k = 0; k < numMoves; ++k) {
			const uint32_t next = static_cast<uint32_t>(mt1[a * numMoves + k]) * n2 +
			                      mt2[b * numMoves + k];
			if (dist[next] == 0xFF) {
				dist[next] = nd;
				queue.push_back(next);
			}
		}
	}
	return dist;
}

} // namespace

const Tables& Tables::get() {
	static const Tables tables;
	return tables;
}

Tables::Tables() {
	Move all[kNumMoves];
	for (int m = 0; m < kNumMoves; ++m)
		all[m] = static_cast<Move>(m);

	// ---- Phase 1
	twistMove = buildMoveTable<uint16_t>(coord::kTwist, all, kNumMoves,
	                                     coord::twist, coord::setTwist);
	flipMove = buildMoveTable<uint16_t>(coord::kFlip, all, kNumMoves,
	                                    coord::flip, coord::setFlip);
	sliceSortedMove = buildMoveTable<uint16_t>(coord::kSliceSorted, all, kNumMoves,
	                                           coord::sliceSorted,
	                                           coord::setSliceSorted);

	// sliceComb の遷移は並び順に依存しないので、sliceSorted の表から取り出す
	std::vector<uint16_t> sliceCombMove(coord::kSliceComb * kNumMoves);
	for (int c = 0; c < coord::kSliceComb; ++c)
		for (int m = 0; m < kNumMoves; ++m)
			sliceCombMove[c * kNumMoves + m] = static_cast<uint16_t>(
			    sliceSortedMove[c * coord::kSlicePerm * kNumMoves + m] /
			    coord::kSlicePerm);

	prunSliceTwist = buildPruneTable(coord::kSliceComb, coord::kTwist,
	                                 sliceCombMove, twistMove, kNumMoves);
	prunSliceFlip = buildPruneTable(coord::kSliceComb, coord::kFlip,
	                                sliceCombMove, flipMove, kNumMoves);

	// ---- Phase 2
	cornerPermMove = buildMoveTable<uint16_t>(coord::kCornerPerm, kPhase2Moves,
	                                          kNumPhase2Moves, coord::cornerPerm,
	                                          coord::setCornerPerm);
	udEdgePermMove = buildMoveTable<uint16_t>(coord::kUdEdgePerm, kPhase2Moves,
	                                          kNumPhase2Moves, coord::udEdgePerm,
	                                          coord::setUdEdgePerm);
	// G1 の中ではスライスエッジは中層から出ないので sliceSorted < 24 のまま
	slicePermMove.resize(coord::kSlicePerm * kNumPhase2Moves);
	for (int p = 0; p < coord::kSlicePerm; ++p)
		for (int k = 0; k < kNumPhase2Moves; ++k)
			slicePermMove[p * kNumPhase2Moves + k] = static_cast<uint8_t>(
			    sliceSortedMove[p * kNumMoves + kPhase2Moves[k]]);

	prunSliceCorner = buildPruneTable(coord::kSlicePerm, coord::kCornerPerm,
	                                  slicePermMove, cornerPermMove,
	                                  kNumPhase2Moves);
	prunSliceEdge = buildPruneTable(coord::kSlicePerm, coord::kUdEdgePerm,
	                                slicePermMove, udEdgePermMove,
	                                kNumPhase2Moves);
}

} // namespace rubik
