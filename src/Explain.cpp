#include "Explain.hpp"

#include <cstdio>

namespace rubik {

Progress measure(const CubieCube& c) {
	Progress p{0, 0, 0, 0, 0};
	for (int i = 0; i < kNumCorners; ++i) {
		p.cornersOriented += c.co[i] == 0;
		p.cornersPlaced += c.cp[i] == i;
	}
	for (int i = 0; i < kNumEdges; ++i) {
		p.edgesOriented += c.eo[i] == 0;
		p.edgesPlaced += c.ep[i] == i;
	}
	for (int i = FR; i <= BR; ++i)
		p.middleEdges += c.ep[i] >= FR;
	return p;
}

std::vector<SolutionStep> splitSolution(const std::vector<Move>& solution,
                                        int phase1Length) {
	const auto mid = solution.begin() + phase1Length;
	return {
		{"Orient", "any face turn",
		 "Twist every corner and flip every edge the right way, and gather the\n"
		 "4 middle-layer edges (FR FL BL BR) into the middle layer.\n"
		 "From then on the cube can be solved with U D R2 L2 F2 B2 only.",
		 {solution.begin(), mid}},
		{"Permute", "U D R2 L2 F2 B2 only",
		 "Move every piece to its home position. These turns never break\n"
		 "the orientation reached in step 1, so only the positions change.",
		 {mid, solution.end()}},
	};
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

std::string row(const std::string& label, const Progress& p, int step) {
	char buf[96];
	if (step == 0)
		std::snprintf(buf, sizeof buf, "    %-6s %5d/8 %6d/12 %6d/4", label.c_str(),
		              p.cornersOriented, p.edgesOriented, p.middleEdges);
	else
		std::snprintf(buf, sizeof buf, "    %-6s %5d/8 %6d/12", label.c_str(),
		              p.cornersPlaced, p.edgesPlaced);
	return buf;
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
		if (s == 0)
			os << "    move   corners   edges  middle   (oriented / in middle layer)\n";
		else
			os << "    move   corners   edges           (in home position)\n";
		os << row("start", measure(c), static_cast<int>(s)) << '\n';
		for (Move m : st.moves) {
			c.apply(m);
			os << row(toString(m), measure(c), static_cast<int>(s)) << '\n';
		}
		total += st.moves.size();
	}
	os << "\nSolved in " << total << " moves";
	if (steps.size() == 2)
		os << " (" << steps[0].moves.size() << " + " << steps[1].moves.size() << ")";
	os << (c.isSolved() ? "." : "  [ERROR: cube is not solved]") << '\n';
}

} // namespace rubik
