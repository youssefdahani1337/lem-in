# lem-in — Project Map & Correction Guide

This file combines two things:
1. **What the code does** (execution order, file-by-file breakdown).
2. **How to test it against the official correction sheet**, using `generator_linux`.

---

## 1. Execution order

`main.c` runs everything in this order:

```
init_farm → read_input → parse_input → find_paths → print_input → simulate → out_flush → free_farm
```

| Step | File | What happens |
|---|---|---|
| `init_farm` | farm.c | zeroed `t_farm` |
| `read_input` | input.c | read all of stdin into memory |
| `parse_input` | parse.c | walk the lines; the first empty or non-compliant one stops the reading |
| `find_paths` | flow.c | min-cost flow on split rooms → room-disjoint paths, best number of paths for this many ants |
| `print_input` | input.c | echo the accepted lines, then an empty line |
| `simulate` | simulate.c | launch the ants and print the `Lx-y` turns |
| `out_flush` | output.c | flush the buffered writer |
| `free_farm` | farm.c | free everything, also used by `error_exit` |

### File-by-file

- **farm.c** — create and free the farm, `error_exit`.
- **utils.c** — zeroed allocation, copy, compare, range-checked `parse_int`.
- **output.c** — buffered output.
- **input.c** — read stdin, echo the farm.
- **parse.c / parse_line.c** — reading loop, then one function per kind of line.
- **rooms.c** — hash table: finding a room by name does not scan the list.
- **graph.c** — builds the graph. Room `i` becomes node `2i` (in) and `2i + 1` (out), joined by an edge of capacity 1: that is the "one ant per room" rule.
- **flow.c** — adds one path at a time at the lowest cost.
- **paths.c** — reads the paths from the flow, shortest first.
- **simulate.c** — plays the turns.
- **visu/** — bonus. Reads `lem-in`'s stdout with the same parser and animates the farm.

### Why it is optimal (for the defense)

- With `k` paths of total length `sum`, `n` ants need `ceil((n + sum) / k) - 1` turns.
- Each round adds the cheapest path. Undoing a tube costs -1, so earlier paths can be rerouted. BFS alone cannot do that, hence Bellman-Ford with a queue.
- Costs never decrease. When a new path is longer than the current number of turns, no later path can help, so we stop.

### Choices to be ready to explain

- After a bad line, only the lines before it are used and echoed. If they are not enough: `ERROR`.
- Rooms after links, duplicate rooms, a second `##start`/`##end`, links to unknown rooms, extra fields and numbers that do not fit in an `int` are bad lines.
- The subject limits rooms, not tubes: with a direct start-end tube all the ants cross in one turn.

- **generator_linux** — compiled map generator (not your code), used by the corrector to produce stress-test maps.

---

## 2. generator_linux — options

```
./generator_linux --help
```

| Flag | Produces | Used to grade |
|---|---|---|
| `--flow-one` | distinct paths, 1 ant | Flow management |
| `--flow-ten` | distinct paths, ~10 ants | Flow management |
| `--flow-thousand` | distinct paths, ~100 ants | Flow management |
| `--big` | ~4000 rooms | Time complexity |
| `--big-superposition` | big map, overlapping paths | Algorithm's accuracy |

Flow/superposition maps include a comment: `#Here is the number of lines required: N` — the exact turn count a correct, optimal solver should output.

---

## 3. Pipeline map

```
                              generator_linux
                                    │
        ┌───────────────┬──────────┼──────────────┬────────────────────┐
        │                │          │              │                    │
   --flow-one       --flow-ten  --flow-thousand   --big          --big-superposition
        │                │          │              │                    │
        └───────┬────────┘          │              │                    │
                 ▼                  ▼              ▼                    ▼
           [distinct-path map]              [~4000-room map]     [overlapping-path map]
                 │                                 │                     │
                 ▼                                 ▼                     ▼
              ./lem-in                         ./lem-in              ./lem-in
                 │                                 │                     │
                 ▼                                 ▼                     ▼
        grep -c "^L" output              time the run             grep -c "^L" output
                 │                                 │                     │
                 ▼                                 ▼                     ▼
     compare to "required" N              ≤3s / ≤6s / ≤9s /     compare to "required" N
     (diff ≤ 3 lines = pass)               ≤12s / ≤15s          (equal or lower = 5/5,
                                          → grading tier         1-2 over = 4/5,
                                                                  3-10 over = 3/5,
                                                                  worse = 1-2/5 or fail)

                              any map
                                 │
                                 ▼
                             ./lem-in
                                 │
                 ┌───────────────┴────────────────┐
                 ▼                                 ▼
     stdout: echoed input + Lx-y turns        piped further:
     → Output format / Path validity          ./lem-in < map | ./visu-hex
     (your own replay checker)                → Bonus: visual sanity check only,
                                                 no grading weight on mandatory part
```

Full pipeline example, exactly as used in the bonus section of the subject:

```
./generator_linux --flow-one | ./lem-in | ./visu-hex
```

---

## 4. Grading sheet → command mapping

| Grading sheet item | Command | Pass condition |
|---|---|---|
| Program runs on stdin | `./lem-in < map` | no crash, prints output |
| Error mgmt (no room/ant/start/end/path) | `echo "<bad map>" \| ./lem-in` | prints `ERROR` (or consistent equivalent), exit cleanly |
| Comments & unknown commands | `./lem-in < map_with_#comments` | ignored, doesn't break parsing |
| Output format | `./lem-in < map` | echoes rooms/links/comments, blank line, then `Lx-y` lines |
| Movements format | any run | `Lx-y` per ant per turn, one line per turn |
| Path validity | your replay-checker script | no double move, no room collision, all ants reach `##end` |
| Flow management | `./generator_linux --flow-one\|--flow-ten\|--flow-thousand \| ./lem-in \| grep -c "^L"` vs `required` in map | diff ≤ 3 lines |
| Time complexity | time `./generator_linux --big \| ./lem-in`, and compare turns with `required` | ≤3s=5/5, ≤6s=4/5, ≤9s=3/5, ≤12s=2/5, ≤15s=1/5, >15s=fail |
| Algorithm's accuracy | `./generator_linux --big-superposition \| ./lem-in \| grep -c "^L"` vs `required` | equal/lower=5/5, +1-2=4/5, +3-10=3/5, worse=1-2/5, no overlap handling=0 (defense stops) |
| Bonus visualizer | `./lem-in < map \| ./visu-hex` | runs cleanly, animates correctly, 0 valgrind leaks |

---

## 5. Quick test script

```bash
#!/bin/sh
# run from the folder containing lem-in, visu-hex, generator_linux

for opt in flow-one flow-ten flow-thousand; do
    ./generator_linux --$opt > /tmp/$opt.map
    req=$(grep -m1 "required" /tmp/$opt.map | grep -oE '[0-9]+')
    got=$(./lem-in < /tmp/$opt.map | grep -c "^L")
    echo "$opt: required=$req got=$got diff=$((got-req))"
done

echo "--- timing and accuracy --big ---"
./generator_linux --big > /tmp/big.map
time ./lem-in < /tmp/big.map > /tmp/big.out
req=$(grep -m1 "required" /tmp/big.map | grep -oE '[0-9]+')
got=$(grep -c "^L" /tmp/big.out)
echo "big: required=$req got=$got diff=$((got-req))"

echo "--- accuracy --big-superposition ---"
./generator_linux --big-superposition > /tmp/bigsup.map
req=$(grep -m1 "required" /tmp/bigsup.map | grep -oE '[0-9]+')
got=$(./lem-in < /tmp/bigsup.map | grep -c "^L")
echo "big-superposition: required=$req got=$got diff=$((got-req))"

echo "--- leaks ---"
valgrind --leak-check=full ./lem-in < /tmp/flow-one.map > /dev/null

echo "--- bonus pipeline ---"
./generator_linux --flow-one | ./lem-in | ./visu-hex
```

---

## 6. Results (4 maps per option)

| Option | Turns over `required` | Time |
|---|---|---|
| `--flow-one`, `--flow-ten`, `--flow-thousand` | 0 (sometimes 1 fewer) | < 0.05s |
| `--big` | 0 | < 0.05s |
| `--big-superposition` | 0 (2 fewer once) | < 0.05s |
