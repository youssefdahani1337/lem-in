# lem-in

> A route planner for an ant farm. Given a network of rooms and tunnels, it finds the best group of paths and moves every ant from **start** to **end** in the fewest possible turns.

Written in **C** as part of the 1337 / 42 curriculum. Only `malloc`, `free`, `read`, `write`, `strerror`, `perror` and `exit` are used.

---

## Table of contents

- [Overview](#overview)
- [The problem](#the-problem)
- [Features](#features)
- [Quick start](#quick-start)
- [Input format](#input-format)
- [Output format](#output-format)
- [How it works](#how-it-works)
- [Why the shortest path is not enough](#why-the-shortest-path-is-not-enough)
- [Project structure](#project-structure)
- [Testing](#testing)
- [Bonus: visu-hex](#bonus-visu-hex)
- [Constraints](#constraints)
- [Author](#author)

---

## Overview

`lem-in` reads a description of an ant farm from standard input, computes an optimal movement plan, and prints it turn by turn.

```bash
./lem-in < farm.map
```

It is a small version of a real optimization problem: **moving many items through a network with limited capacity**, such as evacuating a building, routing traffic or scheduling packets.

## The problem

- A farm is made of **rooms** connected by **tunnels**.
- All ants start in the `##start` room and must reach the `##end` room.
- In one turn, each ant can move **once**, through one tunnel.
- A normal room holds **one ant at a time**. `##start` and `##end` have no limit.
- An ant may enter a room that another ant leaves in the same turn.

**Goal:** bring all ants to `##end` using the **fewest turns** (the fewest output lines).

## Features

- Finds the **optimal set of room-disjoint paths** for the given number of ants
- Reroutes earlier paths when a better combination exists (minimum-cost flow)
- Strict input validation: prints `ERROR` on invalid or insufficient data
- Handles comments, unknown `##` commands and stops reading at the first bad line
- Fast room lookup with a hash table
- Buffered output for large results
- No memory leaks and no crashes on bad input
- Handles maps with about 4000 rooms in well under a second
- Bonus: a terminal visualizer, `visu-hex`

## Quick start

### Build

```bash
make          # builds lem-in
make bonus    # builds visu-hex (if your Makefile provides this rule)
```

### Run

```bash
./lem-in < farm.map
```

### Example

Input:

```
3
##start
0 1 0
##end
1 5 0
2 9 0
3 13 0
0-2
2-3
3-1
```

Output (after the echoed farm and an empty line):

```
L1-2
L1-3 L2-2
L1-1 L2-3 L3-2
L2-1 L3-3
L3-1
```

5 lines = 5 turns. `L1-2` means "ant 1 moves to room 2".

## Input format

```
number_of_ants
the_rooms
the_links
```

| Element | Format | Notes |
|---|---|---|
| Ants | `N` | Must be a positive integer |
| Room | `name x y` | Name never starts with `L` or `#`. Coordinates are integers |
| Tunnel | `name1-name2` | Both rooms must exist |
| Comment | `# text` | Ignored |
| Command | `##start`, `##end` | Mark the **next** room. Unknown `##` commands are ignored |

Rules:

- The order is always: ants, rooms, tunnels.
- Coordinates do not change tunnel length. Every tunnel takes exactly one turn. Only the visualizer uses them.
- An empty or invalid line **stops the reading**. The program continues with what it already read.
- If that is not enough to play (no ants, no start, no end, no path, and so on), it prints `ERROR`.
- Bad lines include: rooms after links, duplicate rooms, a second `##start` or `##end`, links to unknown rooms, extra fields, and numbers that do not fit in an `int`.

## Output format

1. The accepted lines of the farm, echoed back
2. An empty line
3. One line per turn: `Lx-y Lz-w ...`

`x` is the ant number (1 to N) and `y` is the room it moves to. Only ants that actually move are printed.

## How it works

```mermaid
flowchart LR
    A[Read stdin] --> B[Parse and validate]
    B --> C[Build split-room graph]
    C --> D[Min-cost flow<br/>add paths one by one]
    D --> E[Extract paths<br/>shortest first]
    E --> F[Choose number of paths<br/>for N ants]
    F --> G[Simulate and print turns]
```

Execution order in `main.c`:

```
init_farm -> read_input -> parse_input -> find_paths -> print_input -> simulate -> out_flush -> free_farm
```

### 1. Read and parse

All of stdin is read into memory. The parser walks the lines one by one, one function per kind of line (room, tunnel, comment, command). Rooms are stored in a **hash table**, so finding a room by name does not require scanning a list.

### 2. Split every room in two

Each room `i` becomes two graph nodes:

- node `2i` is the **in** door
- node `2i + 1` is the **out** door

They are joined by an edge of **capacity 1**. This encodes the rule "one ant per room": two paths can never go through the same room.

```
        before                         after
     ( room )               [in] --cap 1--> [out]
```

### 3. Find paths with minimum-cost flow

Paths are added **one at a time**, always the cheapest one. Each tunnel costs 1. A new path is allowed to **cancel** a tunnel used by an older path, which costs -1. This is how the algorithm can switch from "one short path" to "two longer paths" when that is better.

A plain BFS cannot handle negative costs, so the search uses **Bellman-Ford with a queue**.

### 4. Decide how many paths to use

With `k` paths whose lengths add up to `sum`, and `n` ants:

```
turns = ceil((n + sum) / k) - 1
```

Example: two paths of length 4 (`sum = 8`) with 4 ants gives `ceil((4 + 8) / 2) - 1 = 5` turns.

The program stops adding paths when the next path is longer than the current number of turns, because costs never decrease and no later path can help.

### 5. Send the ants

On each turn, one ant enters each path, as long as it still has time to arrive before the last turn. Ants on the same path follow each other one step apart, so they never collide.

## Why the shortest path is not enough

Example 3 of the subject:

```
      [start]
       /   |
     [3]  [1]--[5]
     /     |    |
   [4]----[2]  [6]
           |   /
          [end]
```

- **A:** one path of 3 tubes: `start-1-2-end`
- **B:** two paths of 4 tubes: `start-3-4-2-end` and `start-1-5-6-end`

A and B share rooms 1 and 2, so they cannot be mixed.

| Ants | A: one short path | B: two longer paths | Best |
|---:|---:|---:|---|
| 1 | 3 turns | 4 turns | A |
| 2 | 4 turns | 4 turns | tie |
| 3 | 5 turns | 5 turns | tie |
| 4 | 6 turns | 5 turns | B |
| 10 | 12 turns | 8 turns | B |

Keeping the shortest path forever would be wrong here, because it blocks the two paths of B. The best answer depends on the number of ants.

## Project structure

```
lem-in/
├── Makefile
├── includes/            # headers
├── src/
│   ├── main.c           # entry point, runs the pipeline
│   ├── farm.c           # create/free the farm, error_exit
│   ├── utils.c          # zeroed alloc, copy, compare, range-checked parse_int
│   ├── output.c         # buffered writer
│   ├── input.c          # read stdin, echo the farm
│   ├── parse.c          # reading loop
│   ├── parse_line.c     # one function per kind of line
│   ├── rooms.c          # hash table of rooms
│   ├── graph.c          # split-room graph (in/out nodes)
│   ├── flow.c           # min-cost flow, one path at a time
│   ├── paths.c          # read paths from the flow, shortest first
│   ├── simulate.c       # play the turns
│   └── visu/            # bonus visualizer
├── generator_linux      # map generator provided by the school
└── tests.py             # replay checker and test runner
```

> Adjust this tree to match your repository if any file names differ.

## Testing

The school generator produces maps with a known optimal turn count in a comment:
`#Here is the number of lines required: N`

```bash
./generator_linux --help
```

| Flag | Produces | Checks |
|---|---|---|
| `--flow-one` | distinct paths, 1 ant | flow management |
| `--flow-ten` | distinct paths, about 10 ants | flow management |
| `--flow-thousand` | distinct paths, about 100 ants | flow management |
| `--big` | about 4000 rooms | time complexity |
| `--big-superposition` | big map with overlapping paths | accuracy of the algorithm |

### Quick test

```bash
for opt in flow-one flow-ten flow-thousand big big-superposition; do
    ./generator_linux --$opt > /tmp/$opt.map
    req=$(grep -m1 "required" /tmp/$opt.map | grep -oE '[0-9]+')
    got=$(./lem-in < /tmp/$opt.map | grep -c "^L")
    echo "$opt: required=$req got=$got diff=$((got-req))"
done
```

### Checks to run

- **Errors:** missing start, missing end, zero ants, no path, empty input, duplicate room, room starting with `L`
- **Validity:** no ant moves twice in a turn, no two ants share a room, every move uses an existing tunnel, all ants reach `##end` (use a replay checker such as `tests.py`)
- **Memory:** `valgrind --leak-check=full ./lem-in < map > /dev/null`
- **Speed:** `time ./lem-in < /tmp/big.map > /dev/null`

### Results

| Option | Turns over `required` | Time |
|---|---|---|
| `--flow-one`, `--flow-ten`, `--flow-thousand` | 0 (sometimes 1 fewer) | < 0.05 s |
| `--big` | 0 | < 0.05 s |
| `--big-superposition` | 0 (2 fewer once) | < 0.05 s |

## Bonus: visu-hex

`visu-hex` reads the output of `lem-in` and animates the ants (`@`) moving through the farm in the terminal. It uses the same parser as `lem-in`.

```bash
./lem-in < farm.map | ./visu-hex
./generator_linux --flow-one | ./lem-in | ./visu-hex
```

Room coordinates are only used here, to place the rooms on screen.

## Constraints

| Requirement | Detail |
|---|---|
| Language | C |
| Binary name | `lem-in` |
| Makefile | usual rules, no needless recompilation |
| Allowed functions | `malloc`, `free`, `read`, `write`, `strerror`, `perror`, `exit` |
| Stability | no crash, no memory leak |
| Result | the fewest output lines possible |
| Speed | 2 to 3 seconds is great on a 4000-room map |

## Author

**Your Name** — [@your-github](https://github.com/your-github) — 1337 / 42 student

---

*Built as a school project to learn graph algorithms, flow problems and defensive C programming.*