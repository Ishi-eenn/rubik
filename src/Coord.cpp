#include "Coord.hpp"

namespace rubik::coord {

namespace {

int choose(int n, int k) {
	if (k < 0 || k > n)
		return 0;
	int r = 1;
	for (int i = 1; i <= k; ++i)
		r = r * (n - k + i) / i;
	return r;
}

// 0..n-1 の順列の辞書順ランク (Lehmer code)。恒等置換が 0
int rankPerm(const uint8_t* a, int n) {
	int r = 0;
	for (int i = 0; i < n; ++i) {
		int smaller = 0;
		for (int j = i + 1; j < n; ++j)
			if (a[j] < a[i])
				++smaller;
		r = r * (n - i) + smaller;
	}
	return r;
}

void unrankPerm(int r, uint8_t* a, int n) {
	int digit[12];
	for (int i = n - 1; i >= 0; --i) {
		digit[i] = r % (n - i);
		r /= (n - i);
	}
	bool used[12] = {};
	for (int i = 0; i < n; ++i) {
		int k = digit[i];
		for (int v = 0; v < n; ++v) {
			if (used[v])
				continue;
			if (k-- == 0) {
				a[i] = static_cast<uint8_t>(v);
				used[v] = true;
				break;
			}
		}
	}
}

} // namespace

// ---------------------------------------------------------------- twist

int twist(const CubieCube& c) {
	int r = 0;
	for (int i = 0; i < kNumCorners - 1; ++i)
		r = r * 3 + c.co[i];
	return r;
}

void setTwist(CubieCube& c, int v) {
	int sum = 0;
	for (int i = kNumCorners - 2; i >= 0; --i) {
		c.co[i] = static_cast<uint8_t>(v % 3);
		sum += c.co[i];
		v /= 3;
	}
	c.co[kNumCorners - 1] = static_cast<uint8_t>((3 - sum % 3) % 3);
}

// ---------------------------------------------------------------- flip

int flip(const CubieCube& c) {
	int r = 0;
	for (int i = 0; i < kNumEdges - 1; ++i)
		r = r * 2 + c.eo[i];
	return r;
}

void setFlip(CubieCube& c, int v) {
	int sum = 0;
	for (int i = kNumEdges - 2; i >= 0; --i) {
		c.eo[i] = static_cast<uint8_t>(v & 1);
		sum += c.eo[i];
		v >>= 1;
	}
	c.eo[kNumEdges - 1] = static_cast<uint8_t>(sum & 1);
}

// ---------------------------------------------------------------- slice
//
// スライスエッジのある位置 p を q = 11 - p に写し、q の昇順を q0<q1<q2<q3 とすると
//   comb = Σ C(q_i, i+1)   (colex ランク。完成状態 {8,9,10,11} -> {0,1,2,3} で 0)
// perm は「位置 p の昇順に並べたスライスエッジ」の順列ランク。

int sliceSorted(const CubieCube& c) {
	int comb = 0, x = 0;
	uint8_t perm[4];
	for (int q = 0; q < kNumEdges; ++q) {
		int p = kNumEdges - 1 - q;
		if (c.ep[p] >= FR) {
			comb += choose(q, x + 1);
			perm[3 - x] = static_cast<uint8_t>(c.ep[p] - FR);
			++x;
		}
	}
	return comb * kSlicePerm + rankPerm(perm, 4);
}

void setSliceSorted(CubieCube& c, int v) {
	int comb = v / kSlicePerm;
	uint8_t perm[4];
	unrankPerm(v % kSlicePerm, perm, 4);

	c.ep.fill(0xFF);
	int q = kNumEdges - 1;
	for (int i = 3; i >= 0; --i) {
		while (choose(q, i + 1) > comb)
			--q;
		comb -= choose(q, i + 1);
		c.ep[kNumEdges - 1 - q] = static_cast<uint8_t>(FR + perm[3 - i]);
		--q;
	}
	uint8_t other = UR;
	for (int p = 0; p < kNumEdges; ++p)
		if (c.ep[p] == 0xFF)
			c.ep[p] = other++;
}

// ---------------------------------------------------------------- perms

int cornerPerm(const CubieCube& c) { return rankPerm(c.cp.data(), kNumCorners); }

void setCornerPerm(CubieCube& c, int v) { unrankPerm(v, c.cp.data(), kNumCorners); }

int udEdgePerm(const CubieCube& c) { return rankPerm(c.ep.data(), 8); }

void setUdEdgePerm(CubieCube& c, int v) {
	unrankPerm(v, c.ep.data(), 8);
	for (int i = 8; i < kNumEdges; ++i)
		c.ep[i] = static_cast<uint8_t>(i);
}

} // namespace rubik::coord
