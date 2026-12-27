#include "Pocket.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace rubik {

namespace {

constexpr int kNumPerm = 5040;            // 7!
constexpr int kNumOri = 729;              // 3^6
constexpr int kNumStates = kNumPerm * kNumOri;
constexpr int kNumPocketMoves = 9;        // U R F × (90, 180, 270)
constexpr uint8_t kUnknown = 0xFF;

// DBL 以外の 7 か所 (DBL は固定)
constexpr int kSlots[7] = {URF, UFL, ULB, UBR, DFR, DLF, DRB};

Move pocketMove(int i) {
	static const Face kFaces[3] = {Face::U, Face::R, Face::F};
	return makeMove(kFaces[i / 3], i % 3 + 1);
}

// ピース番号 (DBL 以外) を 0..6 に詰める
int rank(int piece) { return piece < DBL ? piece : piece - 1; }

// ---------------------------------------------------------------- 座標

int encodePerm(const CubieCube& c) {
	// Lehmer 符号: 各位置について、それより右にある小さいピースの数
	int idx = 0;
	for (int i = 0; i < 7; ++i) {
		int smaller = 0;
		for (int j = i + 1; j < 7; ++j)
			smaller += rank(c.cp[kSlots[j]]) < rank(c.cp[kSlots[i]]);
		idx = idx * (7 - i) + smaller;
	}
	return idx;
}

CubieCube decodePerm(int idx) {
	int code[7];
	for (int i = 6; i >= 0; --i) {
		code[i] = idx % (7 - i);
		idx /= 7 - i;
	}
	std::vector<int> pool = {URF, UFL, ULB, UBR, DFR, DLF, DRB};
	CubieCube c = CubieCube::solved();
	for (int i = 0; i < 7; ++i) {
		c.cp[kSlots[i]] = static_cast<uint8_t>(pool[code[i]]);
		pool.erase(pool.begin() + code[i]);
	}
	return c;
}

// URF..DLF の 6 か所のひねり (3 進数)。DRB はひねりの和が 0 になるように決まる
int encodeOri(const CubieCube& c) {
	int idx = 0;
	for (int i = 0; i < 6; ++i)
		idx = idx * 3 + c.co[kSlots[i]];
	return idx;
}

CubieCube decodeOri(int idx) {
	CubieCube c = CubieCube::solved();
	int sum = 0;
	for (int i = 5; i >= 0; --i) {
		c.co[kSlots[i]] = static_cast<uint8_t>(idx % 3);
		sum += idx % 3;
		idx /= 3;
	}
	c.co[DRB] = static_cast<uint8_t>((3 - sum % 3) % 3);
	return c;
}

// ---------------------------------------------------------------- 表

struct PocketTables {
	std::vector<std::array<uint16_t, kNumPocketMoves>> permMove;
	std::vector<std::array<uint16_t, kNumPocketMoves>> oriMove;
	std::vector<uint8_t> dist; // perm * kNumOri + ori -> 最短手数

	PocketTables() : permMove(kNumPerm), oriMove(kNumOri), dist(kNumStates, kUnknown) {
		// コーナーの位置とひねりは互いに影響しないので、別々に表を作れる
		for (int p = 0; p < kNumPerm; ++p)
			for (int m = 0; m < kNumPocketMoves; ++m) {
				CubieCube c = decodePerm(p);
				c.apply(pocketMove(m));
				permMove[p][m] = static_cast<uint16_t>(encodePerm(c));
			}
		for (int o = 0; o < kNumOri; ++o)
			for (int m = 0; m < kNumPocketMoves; ++m) {
				CubieCube c = decodeOri(o);
				c.apply(pocketMove(m));
				oriMove[o][m] = static_cast<uint16_t>(encodeOri(c));
			}

		// 完成状態からの BFS
		std::vector<int> frontier{encodePerm(CubieCube::solved()) * kNumOri};
		dist[frontier[0]] = 0;
		for (uint8_t d = 0; !frontier.empty(); ++d) {
			std::vector<int> next;
			for (int s : frontier) {
				const int p = s / kNumOri, o = s % kNumOri;
				for (int m = 0; m < kNumPocketMoves; ++m) {
					const int t = permMove[p][m] * kNumOri + oriMove[o][m];
					if (dist[t] == kUnknown) {
						dist[t] = static_cast<uint8_t>(d + 1);
						next.push_back(t);
					}
				}
			}
			frontier.swap(next);
		}
	}
};

const PocketTables& tables() {
	static const PocketTables t;
	return t;
}

// ---------------------------------------------------------------- 持ち替え

// コーナー部分だけを取り出す (エッジは完成状態に揃える)
CubieCube corners(const CubieCube& c) {
	CubieCube r = CubieCube::solved();
	r.cp = c.cp;
	r.co = c.co;
	return r;
}

// キューブ全体の回転 24 通りが、コーナーをどう動かすか。
// x = R L', y = U D', z = F B' (真ん中の層はコーナーを含まないので、面の手だけで表せる)
const std::vector<CubieCube>& rotations() {
	static const std::vector<CubieCube> rots = [] {
		const CubieCube gens[3] = {
		    corners(moveCube(makeMove(Face::R, 1)) * moveCube(makeMove(Face::L, 3))),
		    corners(moveCube(makeMove(Face::U, 1)) * moveCube(makeMove(Face::D, 3))),
		    corners(moveCube(makeMove(Face::F, 1)) * moveCube(makeMove(Face::B, 3))),
		};
		std::vector<CubieCube> list{CubieCube::solved()};
		for (size_t i = 0; i < list.size(); ++i)
			for (const CubieCube& g : gens) {
				const CubieCube n = list[i] * g;
				bool known = false;
				for (const CubieCube& r : list)
					known = known || r == n;
				if (!known)
					list.push_back(n);
			}
		return list;
	}();
	return rots;
}

const CubieCube& inverseRotation(const CubieCube& r) {
	for (const CubieCube& s : rotations())
		if ((r * s).isSolved())
			return s;
	return rotations()[0];
}

// 全体を r で回したときに、手 m が「どの面の手」に見えるか (r m r^-1 と同じ手)
Move relabel(Move m, const CubieCube& r, const CubieCube& rInv) {
	const CubieCube conj = r * corners(moveCube(m)) * rInv;
	for (Move k = 0; k < kNumMoves; ++k)
		if (corners(moveCube(k)) == conj)
			return k;
	return m;
}

} // namespace

std::vector<Move> solvePocket(const CubieCube& cube) {
	const CubieCube c = corners(cube);

	// DBL のコーナーが DBL に正しい向きで来る持ち替え r を探す
	const CubieCube* rot = &rotations()[0];
	for (const CubieCube& r : rotations()) {
		const CubieCube t = c * r;
		if (t.cp[DBL] == DBL && t.co[DBL] == 0) {
			rot = &r;
			break;
		}
	}
	const CubieCube& rInv = inverseRotation(*rot);

	// 持ち替えた状態 c r を U R F だけで最短に解く
	const PocketTables& t = tables();
	const CubieCube start = c * *rot;
	int p = encodePerm(start), o = encodeOri(start);
	std::vector<Move> solution;
	while (t.dist[p * kNumOri + o] > 0) {
		const uint8_t d = t.dist[p * kNumOri + o];
		for (int m = 0; m < kNumPocketMoves; ++m) {
			const int np = t.permMove[p][m], no = t.oriMove[o][m];
			if (t.dist[np * kNumOri + no] < d) {
				// c r S = 完成 なので c (r S r^-1) = r^-1 (全体を回しただけ)。
				// r S r^-1 は S の各手を「持ち替える前の面」で言い直したもの
				solution.push_back(relabel(pocketMove(m), *rot, rInv));
				p = np;
				o = no;
				break;
			}
		}
	}
	return solution;
}

bool pocketSolved(const CubieCube& cube) {
	const CubieCube c = corners(cube);
	for (const CubieCube& r : rotations())
		if (c == r)
			return true;
	return false;
}

} // namespace rubik
