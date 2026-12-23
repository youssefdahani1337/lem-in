# The code explained, step by step

For a junior C/C++ developer. You need to know pointers, `struct` and `malloc`.
You do not need to know graph algorithms.

Read [PROJECT.md](PROJECT.md) first: it explains the game and its rules. This
file follows the program in the order it runs. Keep the source open next to it.

## Contents

0. [The big picture](#step-0-the-big-picture)
1. [The data](#step-1-the-data)
2. [Reading the input](#step-2-reading-the-input)
3. [Understanding each line](#step-3-understanding-each-line)
4. [Finding a room quickly](#step-4-finding-a-room-quickly)
5. [Building the graph](#step-5-building-the-graph)
6. [Finding the best paths](#step-6-finding-the-best-paths)
7. [Getting the paths out of the graph](#step-7-getting-the-paths-out-of-the-graph)
8. [Moving the ants](#step-8-moving-the-ants)
9. [Output, errors and memory](#step-9-output-errors-and-memory)
10. [The visualizer](#step-10-the-visualizer)
11. [Check that you understood](#step-11-check-that-you-understood)

---

## Step 0: the big picture

`src/main.c` is the whole program in 8 calls:

```c
	farm = init_farm();
	read_input(farm);
	parse_input(farm);
	find_paths(farm);
	print_input(farm);
	simulate(farm);
	out_flush(farm);
	free_farm(farm);
```

```
text on stdin -> rooms and tubes -> graph -> best paths -> moves on stdout
   input.c       parse*.c rooms.c   graph.c  flow.c paths.c  simulate.c
```

One structure, `t_farm`, holds everything. Each function receives a pointer to
it. In C++ this would be a class, and `farm` would be `this`.

Note the order: `print_input` comes **after** `find_paths`. If there is no path
we must print `ERROR` only, so nothing is printed before we are sure.

---

## Step 1: the data

Open `includes/lem_in.h`. The important structures are:

| Structure | What it is |
|---|---|
| `t_room` | a room: name and coordinates |
| `t_link` | a tube: the numbers of its two rooms |
| `t_edge` | a one-way arrow in the graph |
| `t_graph` | all the arrows, plus the arrays used by the search |
| `t_path` | one path: its rooms, and the ants walking on it |
| `t_farm` | everything together |

**Rooms are numbers.** The first room read is 0, the next one is 1, and so on.
Names are only used when reading and printing. Everywhere else, a room is an
`int`, the index in `farm->rooms`.

**Names are not copied.** A room name is a *slice*: a pointer into the input
text, and a length.

```c
typedef struct s_room
{
	char	*name;
	size_t	len;
	int		x;
	int		y;
}	t_room;
```

```
input:  0 1 0 \n k i t c h e n   5 0 \n ...
                 ^
                 name, len = 7
```

There is no `'\0'` after the name, so never use it like a normal C string. In
C++17 this is a `std::string_view`. The advantage: no `malloc` per room. The
condition: `farm->input` must stay alive until the end.

---

## Step 2: reading the input

File: `src/input.c`

We do not know the size of the input. So we read big blocks into a buffer, and
make the buffer bigger when it is nearly full:

```c
	while (n > 0)
	{
		if (farm->input_cap - farm->input_len < READ_SIZE)
			grow_input(farm);
		n = read(0, farm->input + farm->input_len, READ_SIZE);
		if (n > 0)
			farm->input_len += n;
	}
```

- `input_len` is what is used, `input_cap` is what is allocated.
- `read` returns the number of bytes read, 0 at the end, and -1 on error.
- `grow_input` more than doubles the capacity. Growing by a small fixed amount
  would copy the text again and again. `std::vector` uses the same trick.

---

## Step 3: understanding each line

Files: `src/parse.c` and `src/parse_line.c`

`parse_input` cuts the text into lines and stops at the first bad one:

```c
		if (!parse_line(farm, farm->input + pos, end - pos))
			break ;
```

`farm->parsed` then remembers where we stopped, so that only the accepted lines
are printed later.

`parse_line` decides what kind of line it is. `farm->phase` tells where we are
in the file:

| Phase | We expect |
|---|---|
| 0 | the number of ants |
| 1 | a room, or the first tube |
| 2 | only tubes |

```c
	if (line[0] == '#')
		return (parse_command(farm, line, len));
	if (farm->phase == 0)
		return (parse_ants(farm, line, len));
	if (farm->phase == 1 && parse_room(farm, line, len))
		return (1);
	return (parse_link(farm, line, len));
```

Every `parse_...` function returns 1 for a good line and 0 for a bad one.

**`##start` and `##end`** talk about the *next* room. So `parse_command` only
raises a flag (`next_is_start` or `next_is_end`), and `set_role` uses it when
the next room arrives. It refuses two starts, two ends, or one room being both.

**Numbers** go through `parse_int` in `src/utils.c`. It is stricter than
`atoi`: `3abc` and `4294967298` are refused. The value is built in a `long`, so
we can see that it is too big before putting it in an `int`.

**Tubes** are `name1-name2`, but a name may contain `-` too. For `a-b-c`, the
code tries each `-` until both sides are known rooms.

---

## Step 4: finding a room quickly

File: `src/rooms.c`

Each tube line contains two names, and we need their numbers. Comparing with
every room each time would be slow: thousands of tubes times thousands of rooms.

A **hash table** solves this. It is the idea behind `std::unordered_map`:

1. Compute a number from the letters of the name (the *hash*).
2. Use this number as a position in an array.
3. If another room is already there (a *collision*), try the next position.

```c
	slot = 5381;
	i = 0;
	while (i < len)
		slot = slot * 33 + (unsigned char)name[i++];
	slot = (slot ^ (slot >> 17)) & (farm->table_size - 1);
```

- `& (table_size - 1)` is a fast `% table_size`. It only works because
  `table_size` is a power of two.
- The table stores `index + 1`, so 0 can mean "free".
- The table is at least twice as big as the number of rooms, so there is always
  a free place and the loop always ends.

---

## Step 5: building the graph

File: `src/graph.c`

A *graph* is a set of points (**nodes**) joined by arrows (**edges**).

### One ant per room

The search we use knows how to limit an **arrow** ("only one path here"), but
the rule of the game limits a **room**. The trick is to cut each room in two
nodes, with one limited arrow inside:

```
              room i
        +------------------+
 ---->  | in ---(1)--> out |  ---->
        +------------------+
         2*i          2*i+1
```

To cross the room you must use the arrow inside. It accepts one path, so the
room accepts one path.

```c
		if (i != farm->start && i != farm->end)
			add_edge(&farm->graph, 2 * i, 2 * i + 1, 0);
```

From a node you get its room with `node / 2`. Start and end have no inside
arrow: paths begin at the `out` of start and finish at the `in` of end.

### What an arrow contains

```c
typedef struct s_edge
{
	int	to;
	int	next;
	int	cap;
	int	cost;
}	t_edge;
```

- `to`: the node where it goes
- `cap`: how many paths can still use it (0 or 1)
- `cost`: 1 for a tube, because it takes one turn; 0 inside a room
- `next`: the next arrow leaving the same node

`next` makes a **linked list inside an array**: the links are indexes and not
pointers, and -1 means the end. `head[node]` is the first arrow. To visit all
the arrows leaving a node:

```
e = graph->head[node];
while (e >= 0)
{
    /* use graph->edges[e] */
    e = graph->edges[e].next;
}
```

### Every arrow has a reverse

`add_edge` always creates two arrows, one after the other: the real one
(`cap` 1) and its reverse (`cap` 0, opposite cost). The reverse means "cancel
this move". Step 6 shows why we need it.

They are stored in pairs: 0 and 1, 2 and 3, 4 and 5... So:

- the partner of arrow `e` is `e ^ 1` (XOR flips the last bit: 6 <-> 7)
- even numbers are real arrows, odd numbers are reverses

---

## Step 6: finding the best paths

File: `src/flow.c`. This is the heart of the project.

### The loop

```c
	while (farm->path_count < farm->ants)
	{
		len = shortest_path(farm);
		if (len > farm->turns)
			break ;
		push_flow(farm);
		sum += len;
		farm->turns = (farm->ants + sum - 1) / farm->path_count;
	}
```

In words: find the cheapest new path. If it is too long to help, stop. If not,
use it and compute the new number of turns.

### Where the formula comes from

Take a path of length `L` and a game of `T` turns. An ant leaving on turn 1
arrives on turn `L`. One ant leaves each turn, so `T - L + 1` ants can arrive in
time. With `k` paths of total length `sum`, that makes:

```
k * (T + 1) - sum   ants
```

We need at least `n` ants, so `T = ceil((n + sum) / k) - 1`. In integer
arithmetic this is exactly `(n + sum - 1) / k`, the line in the code.

### Following example 3 with 4 ants

```
      [start]
       /   |
     [3]  [1]--[5]
     /     |    |
   [4]----[2]  [6]
           |   /
          [end]
```

**Round 1.** The shortest path is `start-1-2-end`, length 3.
`turns = (4 + 3 - 1) / 1 = 6`.

**Round 2.** Room 2 is taken. The search goes `start-3-4-2`, and there it uses
the **reverse** arrow from 2 back to 1. This means: "the first path does not
need to go from 1 to 2 anymore". From 1 it continues `5-6-end`.

```
start-3  3-4  4-2  cancel 1-2  1-5  5-6  6-end
  1     + 1  + 1      - 1      + 1  + 1   + 1   = 5
```

5 is not more than 6, so we accept it. `sum = 3 + 5 = 8`, and
`turns = (4 + 8 - 1) / 2 = 5`. The tube 1-2 is no longer used, and two clean
paths remain:

```
start-3-4-2-end      length 4
start-1-5-6-end      length 4
```

**Round 3.** There is no other path. The length is `INT_LIMIT`, which is more
than 5, so we stop.

With 1 ant, the loop stops after round 1 because `path_count < ants` becomes
false. The result is the short path and 3 turns.

### The search itself

`shortest_path` is **Bellman-Ford with a queue**:

1. The distance of every node is "infinite", except the source, which is 0.
2. Take a node out of the queue and look at the arrows leaving it.
3. If an arrow gives a shorter distance to a node, save the new distance, and
   put that node in the queue if it is not already there.
4. Stop when the queue is empty.

The core is in `relax`:

```c
		if (edge->cap && graph->dist[node] + edge->cost < graph->dist[edge->to])
		{
			graph->dist[edge->to] = graph->dist[node] + edge->cost;
			graph->prev[edge->to] = e;
```

`prev` remembers the arrow used to reach each node. It lets us walk back from
the end to the start once the search is finished.

**Why not a simple BFS?** BFS supposes that every arrow costs the same. Here
arrows cost 1, 0 or -1, so a longer route may be cheaper.

**The circular queue.** `back = (back + 1) % graph->nodes` goes back to 0 at the
end of the array. A node is never in the queue twice, so the queue never needs
more places than there are nodes.

### Using the path

`push_flow` walks back from the end with `prev`:

```c
		e = graph->prev[node];
		graph->edges[e].cap--;
		graph->edges[e ^ 1].cap++;
		node = graph->edges[e ^ 1].to;
```

The arrow becomes closed and its reverse becomes open. If the path used a
reverse arrow, the same lines open the original one again: that is the
"cancel".

### Why we can stop there

The cheapest new path never becomes cheaper from one round to the next. So if
this one is longer than the current number of turns, the later ones are too. A
path longer than the game cannot bring an ant to the end in time.

---

## Step 7: getting the paths out of the graph

File: `src/paths.c`

After step 6 we have no list of paths, only open and closed arrows. A real tube
that is used is an **even** arrow with **no capacity left**:

```c
	while (e >= 0 && (e % 2 == 1 || graph->edges[e].cap > 0))
		e = graph->edges[e].next;
	return (e);
```

Each used arrow leaving start is the beginning of one path. `fill_path` follows
the used arrows from room to room until the end. There is no choice to make on
the way, because a room belongs to one path only.

The paths are then sorted, shortest first.

---

## Step 8: moving the ants

File: `src/simulate.c`

The paths never cross and each path receives at most one ant per turn, so two
ants can never meet. We do not need to check if a room is empty.

### Who leaves?

```c
		if (*next_ant < farm->ants && turn + path->len - 1 <= farm->turns)
		{
			path->ants[turn % path->len] = ++(*next_ant);
			path->launched = turn;
		}
```

An ant enters a path if there are ants left, **and** if it can arrive before the
last turn. This one condition shares the ants between the paths: long paths
simply stop receiving ants earlier.

### Where is each ant?

An ant that left on turn `launch` is, on turn `turn`, at position
`turn - launch + 1` of its path. So we never store positions, we compute them:

```c
	while (launch <= path->launched)
	{
		print_move(farm, path->ants[launch % path->len],
			path->rooms[turn - launch + 1], first);
		launch++;
	}
```

`path->ants` is a **ring** of `len` places. An ant stays exactly `len` turns on
the path. When its place is used again, it has already arrived.

This is why the program is fast: it only touches the ants that move, never the
ones waiting in start or already at the end.

### The special case

If a tube joins start and end directly (`farm->direct`), all the ants cross in
one turn. The rules limit rooms, not tubes, and the end room has no limit.

---

## Step 9: output, errors and memory

**Output (`src/output.c`).** Each `write` is a call to the system, and it is
slow. So we fill a buffer of 64 KB and call `write` only when it is full, and
once at the end with `out_flush`. `std::cout` does the same. `out_flush` has a
loop because `write` may send only a part of the data.

**Memory (`src/utils.c`).** `ft_alloc` calls `malloc`, checks the result, and
fills the memory with zeros. The rest of the code never has to check for `NULL`.

**Errors (`src/farm.c`).** Everything allocated is stored in `farm`, so one
function can free it all, at any moment:

```c
void	error_exit(t_farm *farm)
{
	free_farm(farm);
	if (write(1, "ERROR\n", 6) < 0)
		exit(2);
	exit(1);
}
```

This is safe even if the farm is half built: pointers that are not used yet are
`NULL` thanks to the zeros, and `free(NULL)` does nothing. In C++ a destructor
would do this job.

---

## Step 10: the visualizer

Files: `src/visu/` and `includes/visu.h`

`visu-hex` is a second program. It reads what `lem-in` prints, and it reuses the
same parser (steps 2 to 4). The parser stops at the empty line, and the moves
begin just after it.

| File | Job |
|---|---|
| `main.c` | the animation loop, and Ctrl+C |
| `setup.c` | terminal size, position of each room on the screen |
| `moves.c` | reads one line of moves |
| `draw.c` | draws rooms and tubes in a grid of characters |
| `render.c` | adds the ants and sends the picture |

- The farm is drawn **once** in `map`. For each picture we copy `map` into
  `screen` and add the ants on top.
- An ant goes from room `from[ant]` to room `to[ant]` in 6 small pictures.
- `\x1b[...` texts are *escape codes*: they move the cursor or change the color.
- Ctrl+C only sets `g_stop` to 1. The loop sees it, stops, and the cursor is
  shown again. A signal handler should do as little as possible.

---

## Step 11: check that you understood

Try to answer before opening the answer.

<details><summary>1. Why is each room split in two nodes?</summary>

The search can limit arrows, not nodes. The arrow between "in" and "out" accepts
one path, so the room does too.
</details>

<details><summary>2. What does <code>e ^ 1</code> give?</summary>

The partner of arrow <code>e</code>: the reverse of a real arrow, or the real
arrow of a reverse.
</details>

<details><summary>3. Why does a reverse arrow cost -1?</summary>

It removes a tube that was already counted, so the total length becomes 1
smaller.
</details>

<details><summary>4. With 1 ant in example 3, why is only one path used?</summary>

One ant can only follow one path. The loop stops when there are as many paths as
ants.
</details>

<details><summary>5. Why does the simulation never check if a room is empty?</summary>

Paths share no room, and ants on the same path leave on different turns, so they
are always in different rooms.
</details>

### Small exercises

1. Print the number of paths and the number of turns on `stderr` at the end of
   `find_paths`, and run it on a `--big` map. Remove it afterwards.
2. In `find_paths`, replace `farm->path_count < farm->ants` with
   `farm->path_count < 1`, run `make && python3 tests.py`, and explain which
   tests fail and why. Then put it back.
3. On paper, compute the turns of example 3 with 10 ants. Then check with the
   program (answer: 8).

### Words to know

| Word | Meaning |
|---|---|
| node, edge | a point and an arrow of the graph |
| capacity | how many paths can still use an edge |
| flow | the set of edges used by the paths |
| residual graph | the graph with its reverse edges |
| minimum-cost flow | the cheapest way to have `k` paths together |
| room-disjoint paths | paths that share no room, except start and end |
