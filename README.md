# Dynamic Route Repair

An existing route can become unusable when obstacles change. I developed a C tool to detect blocked sections and find detours while preserving the parts of the route that remain usable.

I represented routes using linked lists and used breadth-first search to find a reconnection point beyond an obstruction. The tool replaces the affected section, processes further obstacle updates, and displays before-and-after maps so the changes are easy to follow.

The implementation handles both successful repairs and situations where no reconnection is possible. It was validated across **14 automated scenarios** covering changing obstacles, invalid routes and unsuccessful repairs.

## What it does

- Checks five route outcomes: incorrect start, incorrect destination, illegal moves, obstacles on the route, and a valid route.
- Finds a shortest detour to a reachable point further along the existing route, then splices the detour into a singly linked list.
- Processes successive obstacle configurations while retaining previous repairs.
- Reports unrecoverable routes and draws before/after grids in the terminal.

The demonstration runs on simulated grid maps. Potential extensions include navigation simulations, game-character routing and assistive-mobility research.

## Run it

Requirements: a C11 compiler (Clang or GCC), Make, and Python 3 for the checks. There are no third-party runtime libraries.

```sh
make
make demo
make test
make sanitize
```

The last command runs the same checks with AddressSanitizer and UndefinedBehaviorSanitizer. Their availability depends on the compiler and platform.

Without Make:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -O2 src/grid_route.c -o grid-route
./grid-route < examples/changing-obstacles.txt
python3 tests/test_routes.py ./grid-route
```

## Example

The [demo input](examples/changing-obstacles.txt) starts with a straight path across row 3. A block forces an upper detour. A later obstacle configuration forces a lower detour; a final wall makes reconnection impossible.

```text
Before repair                 After first repair
 012345678                     012345678
0                             0
1                             1
2                             2   ***
3I***#***G                    3I***#***G
4                             4
5                             5
6                             6
```

`I` = initial cell, `G` = goal, `#` = obstacle, `*` = visited route cell. Full program output is in [examples/changing-obstacles-output.txt](examples/changing-obstacles-output.txt).

## Input format

```text
rowsxcolumns
[start_row,start_column]
[goal_row,goal_column]
[obstacle_row,obstacle_column]
$
[r,c]->[r,c]->[r,c]
$
[replacement_obstacle_row,replacement_obstacle_column]
```

Coordinates are zero-based. Moves must be one cell up, down, left or right. Obstacle coordinates are optional; each later `$` introduces a complete replacement configuration, not a list of additions. A replacement configuration may be empty. End of input terminates processing.

## Design and scope

The route is a linked list, while the obstacle map is a dynamically allocated flat array. BFS uses a queue and a distance array; reconstruction follows decreasing distances, with up/down/left/right tie-breaking. The selected route suffix is retained when the repaired fragment is inserted.

For a grid with `N = rows * columns` cells and a route of length `L`, one repair attempt takes `O(N + L)` time and `O(N)` additional space. Repeated repairs add further attempts. The resulting complete route is **not guaranteed to be globally shortest**: the objective is to reconnect to the existing route.

The parser assumes valid grid dimensions and endpoints, well-formed separators, and available memory. Some malformed inputs terminate via assertions. Graceful handling of arbitrary malformed inputs is a possible future improvement.

See [docs/design.md](docs/design.md) for implementation details and [docs/validation.md](docs/validation.md) for checks performed.

## Repository layout

```text
src/grid_route.c       Route validation, search, reconstruction and repair
examples/              New demonstration input and captured output
tests/test_routes.py   Black-box checks with independently constructed examples
docs/                  Design and validation notes
.github/workflows/     Automated compilation and validation
```

## Acknowledgements

The initial framework was provided by **Artem Polyvyanyy**. Linked-list helpers were adapted from **Alistair Moffat**. See [ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md) and the source comments for details.
