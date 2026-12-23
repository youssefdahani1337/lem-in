# lem-in — Project Map & Correction Guide

This file combines two things:
1. **What the code does** (execution order, file-by-file breakdown).
2. **How to test it against the official correction sheet**, using `generator_linux`.

---

## 1. Execution order

`main.c` runs everything in this order:

```
init_farm → read_input → parse_input → find_paths → print_input → simulate → buf_flush → free_farm
```

| Step | File | What happens |
|---|---|---|
| `init_farm` | farm.c | zero out `t_farm` |
| `read_input` | input.c | read all of stdin into memory |
| `parse_input` | input.c | walk the text line by line: ant count, `##start`/`##end`, rooms, links, comments |
| `find_paths` | algo.c | Edmonds-Karp on the residual graph → simple, room-disjoint paths |
| `print_input` | main.c / utils.c | echo original input (rooms, links, comments) back to stdout |
| `simulate` | simulate.c | pick best path combination, assign ants, print `Lx-y` turns |
| `buf_flush` | utils.c | flush the buffered writer |
| `free_farm` | farm.c | free everything, zero leaks |

### File-by-file

- **farm.c** — the graph itself: `add_room`, `find_room`, `get_room_index`, `add_link` (flat adjacency matrix), `free_farm`.
- **input.c** — `parse_room_line` (rejects invalid names like `L...`/`#...`, dedupes), `parse_link_line`, `build_adj`.
- **algo.c** — `bfs`/`bfs_aug` (residual search), `cancel_counterflows` (removes opposite flows so paths stay simple), `extract_simple_path`, `add_path`.
- **simulate.c** — `paths_to_array`, `sort_paths`, `calc_turns_k`, `find_optimal_k` → picks how many paths to use and how many ants per path, then simulates turn by turn.
- **utils.c** — buffered `ft_putchar`/`ft_putstr`/`ft_putnbr`, `ft_strlen`/`ft_strdup`/`ft_strndup`/`ft_strcmp`/`ft_atoi`/`ft_strchr`/`ft_isdigit`/`ft_isspace`, `error_exit`.
- **visu-hex.c** — bonus. Reads `lem-in`'s stdout, renders an animated top-down view with ANSI escapes.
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
| Time complexity | time `./generator_linux --big \| ./lem-in` | ≤3s=5/5, ≤6s=4/5, ≤9s=3/5, ≤12s=2/5, ≤15s=1/5, >15s=fail |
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

echo "--- timing --big ---"
./generator_linux --big > /tmp/big.map
time ./lem-in < /tmp/big.map > /dev/null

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

## 6. Known open issue (as of last test run)

`--big-superposition` is currently producing **significantly more turns than the
`required` comment specifies** (seen: 27-43 lines over across 3 runs, vs. a ≤3-10
tolerance for a passing score). Distinct-path tests (`--flow-one/-ten/-thousand`)
and timing (`--big`) both pass cleanly. This points to `algo.c`/`simulate.c` not
finding or using the optimal combination of overlapping paths on large graphs —
worth debugging before the defense, since this criterion can end the defense early
if scored 0.
