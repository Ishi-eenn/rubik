#include "CubieCube.hpp"

namespace rubik {

namespace {

// 基本 6 手 (90度時計回り)。
// 「位置 i に、どのピースが、どのひねり/反転で移ってくるか」を記述する。
const CubieCube kBasicMoves[kNumFaces] = {
	// U
	{{UBR, URF, UFL, ULB, DFR, DLF, DBL, DRB},
	 {0, 0, 0, 0, 0, 0, 0, 0},
	 {UB, UR, UF, UL, DR, DF, DL, DB, FR, FL, BL, BR},
	 {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	// R
	{{DFR, UFL, ULB, URF, DRB, DLF, DBL, UBR},
	 {2, 0, 0, 1, 1, 0, 0, 2},
	 {FR, UF, UL, UB, BR, DF, DL, DB, DR, FL, BL, UR},
	 {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	// F
	{{UFL, DLF, ULB, UBR, URF, DFR, DBL, DRB},
	 {1, 2, 0, 0, 2, 1, 0, 0},
	 {UR, FL, UL, UB, DR, FR, DL, DB, UF, DF, BL, BR},
	 {0, 1, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0}},
	// D
	{{URF, UFL, ULB, UBR, DLF, DBL, DRB, DFR},
	 {0, 0, 0, 0, 0, 0, 0, 0},
	 {UR, UF, UL, UB, DF, DL, DB, DR, FR, FL, BL, BR},
	 {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	// L
	{{URF, ULB, DBL, UBR, DFR, UFL, DLF, DRB},
	 {0, 1, 2, 0, 0, 2, 1, 0},
	 {UR, UF, BL, UB, DR, DF, FL, DB, FR, UL, DL, BR},
	 {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
	// B
	{{URF, UFL, UBR, DRB, DFR, DLF, ULB, DBL},
	 {0, 0, 1, 2, 0, 0, 2, 1},
	 {UR, UF, UL, BR, DR, DF, DL, BL, FR, FL, UB, DB},
	 {0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 1}},
};

std::array<CubieCube, kNumMoves> buildMoveTable() {
	std::array<CubieCube, kNumMoves> table{};
	for (int f = 0; f < kNumFaces; ++f) {
		CubieCube c = CubieCube::solved();
		for (int p = 1; p <= 3; ++p) {
			c = c * kBasicMoves[f];
			table[f * 3 + (p - 1)] = c;
		}
	}
	return table;
}

template <size_t N>
int permutationParity(const std::array<uint8_t, N>& p) {
	int inv = 0;
	for (size_t i = 0; i < N; ++i)
		for (size_t j = i + 1; j < N; ++j)
			if (p[i] > p[j])
				++inv;
	return inv & 1;
}

} // namespace

const CubieCube& moveCube(Move m) {
	static const std::array<CubieCube, kNumMoves> table = buildMoveTable();
	return table[m];
}

CubieCube CubieCube::solved() {
	CubieCube c{};
	for (int i = 0; i < kNumCorners; ++i)
		c.cp[i] = static_cast<uint8_t>(i);
	for (int i = 0; i < kNumEdges; ++i)
		c.ep[i] = static_cast<uint8_t>(i);
	return c;
}

CubieCube CubieCube::operator*(const CubieCube& b) const {
	CubieCube r;
	for (int i = 0; i < kNumCorners; ++i) {
		r.cp[i] = cp[b.cp[i]];
		r.co[i] = static_cast<uint8_t>((co[b.cp[i]] + b.co[i]) % 3);
	}
	for (int i = 0; i < kNumEdges; ++i) {
		r.ep[i] = ep[b.ep[i]];
		r.eo[i] = static_cast<uint8_t>((eo[b.ep[i]] + b.eo[i]) & 1);
	}
	return r;
}

bool CubieCube::operator==(const CubieCube& o) const {
	return cp == o.cp && co == o.co && ep == o.ep && eo == o.eo;
}

void CubieCube::apply(Move m) { *this = *this * moveCube(m); }

void CubieCube::apply(const std::vector<Move>& seq) {
	for (Move m : seq)
		apply(m);
}

bool CubieCube::isSolved() const { return *this == solved(); }

int CubieCube::cornerParity() const { return permutationParity(cp); }
int CubieCube::edgeParity() const { return permutationParity(ep); }

bool CubieCube::isValid() const {
	unsigned seenC = 0, seenE = 0;
	int twist = 0, flip = 0;
	for (int i = 0; i < kNumCorners; ++i) {
		if (cp[i] >= kNumCorners || co[i] > 2)
			return false;
		seenC |= 1u << cp[i];
		twist += co[i];
	}
	for (int i = 0; i < kNumEdges; ++i) {
		if (ep[i] >= kNumEdges || eo[i] > 1)
			return false;
		seenE |= 1u << ep[i];
		flip += eo[i];
	}
	return seenC == 0xFFu && seenE == 0xFFFu && twist % 3 == 0 &&
	       flip % 2 == 0 && cornerParity() == edgeParity();
}

} // namespace rubik
