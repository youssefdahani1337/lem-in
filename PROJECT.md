# lem-in: the project explained

## 1. The idea

There is an ant farm made of **rooms** joined by **tubes**. All the ants begin
in the `##start` room and must reach the `##end` room.

**The goal: bring every ant to the end in as few turns as possible.**

The program reads the farm on its standard input, finds the best paths, and
prints the moves of the ants turn by turn:

```
./lem-in < farm.map
```

## 2. The input

```
3               number of ants
##start         the next room is the start
0 1 0           a room: name x y
##end           the next room is the end
1 5 0
2 9 0
3 13 0
#hello          a comment
0-2             a tube: name1-name2
2-3
3-1
```

(The explanations on the right are not part of the file.)

- The order is always: ants, then rooms, then tubes.
- A line starting with `#` is a comment. A line starting with `##` is a
  command. Unknown commands are ignored.
- A room name never starts with `L` or `#`.
- Coordinates are integers. Only the visualizer uses them: they do **not**
  change the length of a tube. Every tube takes one turn.
- An empty or invalid line stops the reading. The program continues with what
  it has already read.
- If that is not enough to play (no ants, no start, no end, no path...), it
  prints `ERROR`.

## 3. The rules of the game

1. All the ants are in `##start` at the beginning.
2. In one turn, each ant can move once, through one tube.
3. A room holds **one ant at a time**, except `##start` and `##end`.
4. An ant can enter a room that another ant leaves during the same turn.

## 4. The output

First the farm, then an empty line, then one line per turn. `L1-2` means
"ant 1 moves to room 2". Only the ants that move are printed.

For the farm above, `[0]-[2]-[3]-[1]`, with 3 ants:

```
L1-2                   ant 1 leaves
L1-3 L2-2              ant 1 moves on, ant 2 leaves
L1-1 L2-3 L3-2         ant 1 has arrived
L2-1 L3-3              ant 2 has arrived
L3-1                   ant 3 has arrived
```

5 lines = 5 turns. Fewer lines is better.

## 5. Why it is difficult

The shortest path is not always enough. Example 3 of the subject:

```
      [start]
       /   |
     [3]  [1]--[5]
     /     |    |
   [4]----[2]  [6]
           |   /
          [end]
```

There are two ways to use this farm:

- **A:** one path of 3 tubes: `start-1-2-end`
- **B:** two paths of 4 tubes: `start-3-4-2-end` and `start-1-5-6-end`

A and B cannot be mixed, because they share rooms 1 and 2.

| Ants | A: one short path | B: two longer paths | Best |
|---|---|---|---|
| 1 | 3 turns | 4 turns | A |
| 2 | 4 turns | 4 turns | same |
| 3 | 5 turns | 5 turns | same |
| 4 | 6 turns | 5 turns | B |
| 10 | 12 turns | 8 turns | B |

So the program must find **the best group of paths for this number of ants**.
Taking the shortest path first and keeping it forever is wrong: here it blocks
the two paths of B.

## 6. How this program solves it

1. **Read** the farm and store the rooms and tubes.
2. **Split each room in two**, "in" and "out", joined by a link that only one
   path can use. Two paths can then never share a room.
3. **Add paths one by one**, always the cheapest one. A new path may cancel a
   tube used by an older path: this is how the program goes from A to B.
4. **Count the turns** after each path. With `k` paths of total length `sum`
   and `n` ants:

   ```
   turns = ceil((n + sum) / k) - 1
   ```

   Example, B with 4 ants: `ceil((4 + 8) / 2) - 1 = 5`.
5. **Stop** when the next path is longer than the current number of turns: it
   cannot help anymore.
6. **Send the ants.** On each turn, one ant enters each path, if it still has
   time to arrive before the last turn.

The name of this method is **minimum-cost flow**. The search used for each path
is **Bellman-Ford with a queue**.

## 7. What the subject requires

| Requirement | Detail |
|---|---|
| Language | C |
| Program name | `lem-in` |
| Makefile | the usual rules, and no useless recompilation |
| Allowed functions | `malloc`, `free`, `read`, `write`, `strerror`, `perror`, `exit` |
| Stability | no crash and no memory leak |
| Result | the fewest lines possible |
| Speed | 2 or 3 seconds is great with 4000 rooms, 15 seconds is too much |
| Bonus | a visualizer, only graded if the mandatory part is perfect |

## 8. The bonus

`visu-hex` reads the output of `lem-in` and shows the ants (`@`) moving in the
terminal:

```
./lem-in < farm.map | ./visu-hex
```

## 9. Try it

```
make
./generator_linux --big > big.map
./lem-in < big.map
python3 tests.py
```

[TESTING_GUIDE.md](TESTING_GUIDE.md) describes each source file and how to test
the project against the correction sheet.
