#include "Explain.hpp"

#include <cstdio>

namespace rubik {

namespace {

// エッジのスライス: 0 = M (UF UB DF DB), 1 = S (UR UL DR DL), 2 = E (FR FL BL BR)
int edgeSlice(int e) {
	if (e >= FR)
		return 2;
	return (e == UF || e == UB || e == DF || e == DB) ? 0 : 1;
}

// コーナーのテトラッド: 互いに隣り合わない 4 個ずつの組
//   {URF, ULB, DLF, DRB} と {UFL, UBR, DFR, DBL}
int cornerTetrad(int c) {
	return (c == URF || c == ULB || c == DLF || c == DRB) ? 0 : 1;
}

} // namespace

Progress measure(const CubieCube& c) {
	Progress p{0, 0, 0, 0, 0, 0, 0};
	for (int i = 0; i < kNumCorners; ++i) {
		p.cornersOriented += c.co[i] == 0;
		p.cornersPlaced += c.cp[i] == i;
		p.cornersInTetrad += cornerTetrad(c.cp[i]) == cornerTetrad(i);
	}
	for (int i = 0; i < kNumEdges; ++i) {
		p.edgesOriented += c.eo[i] == 0;
		p.edgesPlaced += c.ep[i] == i;
		p.edgesInSlice += edgeSlice(c.ep[i]) == edgeSlice(i);
	}
	for (int i = FR; i <= BR; ++i)
		p.middleEdges += c.ep[i] >= FR;
	return p;
}

const MetricInfo& metricInfo(Metric m) {
	static const MetricInfo kInfo[] = {
		{"corners", "Corners oriented", 8},
		{"edges", "Edges oriented", 12},
		{"middle", "Middle edges in middle layer", 4},
		{"corners", "Corners placed", 8},
		{"edges", "Edges placed", 12},
		{"slices", "Edges in their slice", 12},
		{"tetrads", "Corners in their tetrad", 8},
	};
	return kInfo[static_cast<int>(m)];
}

int metricValue(const Progress& p, Metric m) {
	switch (m) {
	case Metric::CornersOriented: return p.cornersOriented;
	case Metric::EdgesOriented: return p.edgesOriented;
	case Metric::MiddleEdges: return p.middleEdges;
	case Metric::CornersPlaced: return p.cornersPlaced;
	case Metric::EdgesPlaced: return p.edgesPlaced;
	case Metric::EdgesInSlice: return p.edgesInSlice;
	case Metric::CornersInTetrad: return p.cornersInTetrad;
	}
	return 0;
}

std::vector<SolutionStep> splitSolution(const std::vector<Move>& solution,
                                        int phase1Length) {
	const auto mid = solution.begin() + phase1Length;
	return {
		{"Orient", "any face turn",
		 "Twist every corner and flip every edge the right way, and gather the\n"
		 "4 middle-layer edges (FR FL BL BR) into the middle layer.\n"
		 "From then on the cube can be solved with U D R2 L2 F2 B2 only.",
		 "oriented / in middle layer",
		 {Metric::CornersOriented, Metric::EdgesOriented, Metric::MiddleEdges},
		 {solution.begin(), mid}},
		{"Permute", "U D R2 L2 F2 B2 only",
		 "Move every piece to its home position. These turns never break\n"
		 "the orientation reached in step 1, so only the positions change.",
		 "in home position",
		 {Metric::CornersPlaced, Metric::EdgesPlaced},
		 {mid, solution.end()}},
	};
}

std::vector<SolutionStep> splitThistlethwaite(const std::vector<Move>& solution,
                                              const std::vector<int>& phaseLengths) {
	std::vector<SolutionStep> steps = {
		{"Flip edges", "any face turn",
		 "Flip every edge the right way.\n"
		 "From then on F and B are only turned by half turns (F2 B2).",
		 "oriented",
		 {Metric::EdgesOriented},
		 {}},
		{"Twist corners", "U D R L F2 B2",
		 "Twist every corner (U/D sticker on the U/D face) and gather the\n"
		 "4 middle-layer edges into the middle layer.\n"
		 "From then on R and L are only turned by half turns too.",
		 "oriented / in middle layer",
		 {Metric::CornersOriented, Metric::MiddleEdges},
		 {}},
		{"Slices and tetrads", "U D R2 L2 F2 B2",
		 "Put every edge into its own slice (M, S or E) and every corner into\n"
		 "its tetrad, in an arrangement that half turns alone can finish.",
		 "in their slice / tetrad",
		 {Metric::EdgesInSlice, Metric::CornersInTetrad},
		 {}},
		{"Finish", "half turns only (U2 D2 R2 L2 F2 B2)",
		 "Move every piece to its home position with half turns only.",
		 "in home position",
		 {Metric::CornersPlaced, Metric::EdgesPlaced},
		 {}},
	};
	size_t pos = 0;
	for (size_t i = 0; i < steps.size() && i < phaseLengths.size(); ++i) {
		const size_t end = pos + static_cast<size_t>(phaseLengths[i]);
		steps[i].moves.assign(solution.begin() + pos, solution.begin() + end);
		pos = end;
	}
	return steps;
}

std::vector<SolutionStep> pocketSteps(const std::vector<Move>& solution) {
	return {{"Solve", "optimal (fewest moves)", "", "", {}, solution}};
}

namespace {

void printGoal(std::ostream& os, const std::string& goal) {
	size_t start = 0;
	bool first = true;
	while (start <= goal.size()) {
		size_t end = goal.find('\n', start);
		if (end == std::string::npos)
			end = goal.size();
		os << (first ? "  Goal: " : "        ") << goal.substr(start, end - start)
		   << '\n';
		first = false;
		start = end + 1;
	}
}

std::string row(const std::string& label, const Progress& p,
                const std::vector<Metric>& metrics) {
	char buf[32];
	std::snprintf(buf, sizeof buf, "    %-6s", label.c_str());
	std::string out = buf;
	for (Metric m : metrics) {
		const std::string cell =
		    std::to_string(metricValue(p, m)) + "/" + std::to_string(metricInfo(m).max);
		std::snprintf(buf, sizeof buf, " %8s", cell.c_str());
		out += buf;
	}
	return out;
}

std::string header(const SolutionStep& st) {
	char buf[32];
	std::string out = "    move  ";
	for (Metric m : st.metrics) {
		std::snprintf(buf, sizeof buf, " %8s", metricInfo(m).column);
		out += buf;
	}
	return out + "   (" + st.legend + ")";
}

} // namespace

void printSteps(std::ostream& os, const CubieCube& start,
                const std::vector<SolutionStep>& steps) {
	CubieCube c = start;
	size_t total = 0;
	for (size_t s = 0; s < steps.size(); ++s) {
		const SolutionStep& st = steps[s];
		os << "\nStep " << s + 1 << "/" << steps.size() << ": " << st.title << "  ("
		   << st.moves.size() << " moves, " << st.moveset << ")\n";
		printGoal(os, st.goal);
		if (st.moves.empty()) {
			os << "  Already done.\n";
			continue;
		}
		os << "  Moves: " << toString(st.moves) << "\n\n";
		os << header(st) << '\n';
		os << row("start", measure(c), st.metrics) << '\n';
		for (Move m : st.moves) {
			c.apply(m);
			os << row(toString(m), measure(c), st.metrics) << '\n';
		}
		total += st.moves.size();
	}
	os << "\nSolved in " << total << " moves";
	if (steps.size() > 1) {
		os << " (";
		for (size_t s = 0; s < steps.size(); ++s)
			os << (s ? " + " : "") << steps[s].moves.size();
		os << ")";
	}
	os << (c.isSolved() ? "." : "  [ERROR: cube is not solved]") << '\n';
}

} // namespace rubik
