# Design notes

## State and ownership

`grid_t` stores dimensions, endpoints and a flat obstacle map. Each `state_t` owns a separately allocated `cell_t`; `route_t` stores head and tail pointers. Removing a route node frees its cell and node. The grid map and grid structure are released at program termination.

The flat index is `row * columns + column`. Bounds are checked before ordinary route cells are used to access the map. Initial and goal coordinates are input preconditions.

## Repair process

1. Validate the route, checking the start, goal, legal moves and blocks in that order.
2. Locate the last safe route node before the first blocked cell.
3. Mark unblocked cells in the remaining route suffix as reconnection targets.
4. Run BFS through free cells, stopping when a target is discovered.
5. Reconstruct a detour by following decreasing distance values.
6. Free the replaced route nodes and splice in the detour, retaining the existing reconnection node.
7. Under a later obstacle configuration, repeat repairs until the route is valid or no further reconnection is possible.

Neighbour order is up, down, left, right. Reconstruction uses the same tie-breaking order. Repeated coordinates in the suffix map to the first occurrence.

## Tradeoffs

- **BFS rather than a heuristic search:** simple shortest-distance reasoning on an unweighted four-neighbour grid; no claim of an A* or D* implementation.
- **Linked-list splicing:** retains the unaffected suffix, but adds pointer and ownership complexity.
- **Flat arrays for the search:** straightforward indexing and bounded queue capacity; memory use grows with the total grid size.
- **Local repair:** respects the existing route, but does not find a globally shortest path from start to goal.
- **Assertions:** check input-format assumptions, but do not provide graceful recovery from arbitrary malformed files or allocation failures.

## Complexity

Let `N` be the total number of grid cells and `L` the current route length. Scanning the route and setting suffix targets cost `O(L)`. Initialising search arrays, BFS and distance-based reconstruction cost `O(N)` in the worst case. Replacing route nodes is bounded by the replaced segment length. Thus one repair attempt is `O(N + L)` time with `O(N)` additional search storage. Persistent route storage is `O(L)`.
