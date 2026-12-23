"""Black-box checks using independently constructed synthetic examples."""

from collections import deque
from pathlib import Path
import re
import subprocess
import sys
import unittest

BINARY = Path(sys.argv.pop(1)).resolve() if len(sys.argv) > 1 else None
CELL = re.compile(r"\[(-?\d+),(-?\d+)\]")


def encode(rows, cols, start, goal, blocks, route, updates=()):
    def cell(p):
        return f"[{p[0]},{p[1]}]"

    lines = [f"{rows}x{cols}", cell(start), cell(goal)]
    lines.extend(map(cell, blocks))
    lines.extend(["$", "->".join(map(cell, route))])
    for update in updates:
        lines.append("$")
        lines.extend(map(cell, update))
    return "\n".join(lines) + "\n"


def printed_routes(output):
    routes, current = [], []
    for line in output.splitlines():
        if line.startswith("["):
            current.extend(tuple(map(int, p)) for p in CELL.findall(line))
            if line.endswith("."):
                routes.append(current)
                current = []
    return routes


def shortest_distance(rows, cols, start, goal, blocks):
    """Independent whole-grid oracle for cases where the goal is the target."""
    blocked = set(blocks)
    seen = {start}
    queue = deque([(start, 0)])
    while queue:
        (r, c), depth = queue.popleft()
        if (r, c) == goal:
            return depth
        for candidate in [(r, c - 1), (r, c + 1), (r - 1, c), (r + 1, c)]:
            rr, cc = candidate
            if (0 <= rr < rows and 0 <= cc < cols
                    and candidate not in blocked and candidate not in seen):
                seen.add(candidate)
                queue.append((candidate, depth + 1))
    return None


class RouteChecks(unittest.TestCase):
    def run_case(self, *args, **kwargs):
        result = subprocess.run(
            [str(BINARY)], input=encode(*args, **kwargs),
            capture_output=True, text=True, timeout=10,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "", result.stderr)
        return result.stdout

    def assert_valid(self, route, rows, cols, start, goal, blocks):
        self.assertEqual(route[0], start)
        self.assertEqual(route[-1], goal)
        for r, c in route:
            self.assertTrue(0 <= r < rows and 0 <= c < cols)
            self.assertNotIn((r, c), blocks)
        for a, b in zip(route, route[1:]):
            self.assertEqual(abs(a[0] - b[0]) + abs(a[1] - b[1]), 1)

    def test_valid_route_is_retained(self):
        route = [(0, 0), (0, 1), (0, 2), (1, 2), (2, 2)]
        out = self.run_case(3, 3, route[0], route[-1], [], route)
        self.assertIn("The route is valid!", out)
        self.assertEqual(printed_routes(out), [route])
        self.assertNotIn("==STAGE 2", out)

    def test_wrong_initial_has_priority(self):
        out = self.run_case(3, 3, (0, 0), (2, 2), [(0, 1)], [(0, 1), (0, 2)])
        self.assertIn("Initial cell in the route is wrong!", out)
        self.assertNotIn("Goal cell in the route is wrong!", out)

    def test_wrong_goal_has_priority(self):
        out = self.run_case(3, 3, (0, 0), (2, 2), [(0, 0)], [(0, 0), (0, 2)])
        self.assertIn("Goal cell in the route is wrong!", out)
        self.assertNotIn("There is an illegal move", out)

    def test_diagonal_move_is_rejected(self):
        out = self.run_case(2, 2, (0, 0), (1, 1), [], [(0, 0), (1, 1)])
        self.assertIn("There is an illegal move in this route!", out)

    def test_out_of_bounds_route_is_rejected(self):
        out = self.run_case(2, 2, (0, 0), (0, 1), [], [(0, 0), (-1, 0), (0, 1)])
        self.assertIn("There is an illegal move in this route!", out)

    def test_empty_route_is_rejected(self):
        out = self.run_case(2, 2, (0, 0), (1, 1), [], [])
        self.assertIn("Initial cell in the route is wrong!", out)

    def test_single_block_detour_and_tie_order(self):
        route = [(1, c) for c in range(5)]
        out = self.run_case(3, 5, route[0], route[-1], [(1, 2)], route)
        repaired = printed_routes(out)[-1]
        self.assert_valid(repaired, 3, 5, route[0], route[-1], {(1, 2)})
        self.assertEqual(repaired, [(1, 0), (1, 1), (0, 1), (0, 2), (0, 3), (1, 3), (1, 4)])

    def test_unreachable_suffix_leaves_route_unchanged(self):
        route = [(1, c) for c in range(5)]
        blocks = [(r, 2) for r in range(3)]
        out = self.run_case(3, 5, route[0], route[-1], blocks, route)
        self.assertIn("The route cannot be repaired!", out)
        self.assertEqual(printed_routes(out), [route])

    def test_repeated_route_coordinates(self):
        route = [(1, 0), (1, 1), (1, 2), (1, 1), (1, 2), (1, 3), (1, 4)]
        out = self.run_case(3, 5, route[0], route[-1], [(1, 2)], route)
        self.assert_valid(printed_routes(out)[-1], 3, 5, route[0], route[-1], {(1, 2)})

    def test_obstacle_updates_and_empty_configuration(self):
        route = [(3, c) for c in range(9)]
        update = [(3, 4), (2, 3), (2, 4), (2, 5)]
        out = self.run_case(7, 9, route[0], route[-1], [(3, 4)], route, [update, []])
        routes = printed_routes(out)
        self.assertEqual(len(routes), 3)
        self.assert_valid(routes[-1], 7, 9, route[0], route[-1], set(update))
        self.assertIn((4, 4), routes[-1])
        self.assertIn("==STAGE 2", out)
        final_grid = out.split("================================================\n")[-2]
        self.assertNotIn("#", final_grid)

    def test_duplicate_blocks_are_counted_once(self):
        route = [(0, 0), (0, 1), (0, 2)]
        out = self.run_case(3, 3, route[0], route[-1], [(2, 2), (2, 2)], route)
        self.assertIn("The grid has 1 block(s).", out)

    def test_repair_keeps_success_before_later_failure(self):
        route = [(2, c) for c in range(9)]
        blocks = [(2, 2)] + [(r, 6) for r in range(5)]
        out = self.run_case(5, 9, route[0], route[-1], [], route, [blocks])
        self.assertIn("The route cannot be repaired!", out)
        stage2 = out.split("==STAGE 2", 1)[1]
        before, after, _ = stage2.split("-" * 48 + "\n")
        self.assertIn("\n1      #  \n", before)
        self.assertIn("\n1 ***  #  \n", after)  # the first detour survives the later failure

    def test_one_cell_grid(self):
        out = self.run_case(1, 1, (0, 0), (0, 0), [], [(0, 0)])
        self.assertIn("The route is valid!", out)
        self.assertEqual(printed_routes(out), [[(0, 0)]])

    def test_bfs_distance_matches_independent_oracle(self):
        route = [(0, 0), (0, 1), (0, 2)]
        blocks = [(0, 1)]
        out = self.run_case(4, 4, route[0], route[-1], blocks, route)
        repaired = printed_routes(out)[-1]
        self.assert_valid(repaired, 4, 4, route[0], route[-1], set(blocks))
        self.assertEqual(len(repaired) - 1, shortest_distance(4, 4, route[0], route[-1], blocks))


if __name__ == "__main__":
    if BINARY is None or not BINARY.is_file():
        raise SystemExit("Usage: python3 tests/test_routes.py path/to/grid-route")
    unittest.main(verbosity=2)
