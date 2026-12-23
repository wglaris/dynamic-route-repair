# Validation

The portfolio version was compiled locally with Apple Clang, C11, `-Wall -Wextra -Wpedantic`. Compilation produced no warnings.

## Automated checks

`make test` passed **14 newly constructed black-box scenarios**:

1. Valid route retained without unnecessary repair.
2. Incorrect initial cell reported before other failures.
3. Incorrect goal reported before move and obstacle checks.
4. Diagonal move rejected.
5. Out-of-bounds route coordinate rejected.
6. Empty route rejected.
7. Single blocked cell repaired with deterministic tie-breaking.
8. Unreachable suffix reported without replacing the existing route.
9. Repeated coordinates in the route suffix handled.
10. Successive obstacle maps and an empty replacement map processed.
11. Duplicate block coordinates counted once.
12. Successful partial repair retained when a later segment cannot be repaired.
13. One-cell grid accepted.
14. A detour length compared with an independent shortest-distance oracle in a case whose only suffix target is the goal.

`make sanitize` passed the same 14 scenarios with AddressSanitizer and UndefinedBehaviorSanitizer and no diagnostics on the tested paths. This does not establish correctness for every input, absence of every memory error, or performance at scale.

The GitHub Actions workflow compiles the program and runs the same validation commands. No execution-time improvement or benchmark result is claimed.
