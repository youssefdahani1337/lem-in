#!/usr/bin/env python3
"""Tests for lem-in. Usage: make && python3 tests.py [number_of_random_maps]

Every move is replayed (tubes, one ant per room, everyone arrives) and the
number of turns is compared with the optimal one, computed separately here.
"""
import os
import random
import re
import shutil
import subprocess
import sys
import time
from collections import deque

HERE = os.path.dirname(os.path.abspath(__file__))
LEMIN = os.path.join(HERE, "lem-in")
VISU = os.path.join(HERE, "visu-hex")
GENERATOR = os.path.join(HERE, "generator_linux")
TIMEOUT = 15
INF = 10 ** 9
results = {"ok": 0, "KO": 0}

ROOMS = "##start\na 0 0\n##end\nb 1 1\nc 2 2\n"
LINKS = "a-c\nc-b\n"
EXAMPLE_1 = "##start\n0 1 0\n##end\n1 5 0\n2 9 0\n3 13 0\n0-2\n2-3\n3-1\n"
EXAMPLE_2 = ("1 0 2\n##start\n0 2 0\n##end\n4 2 6\n2 4 2\n3 4 4\n"
             "0-1\n0-2\n2-3\n3-4\n4-1\n")
EXAMPLE_3 = ("3 2 2\n##start\nstart 4 0\n##end\nend 4 6\n4 0 4\n1 4 2\n2 4 4\n"
             "5 8 2\n6 8 4\nstart-1\n3-4\n2-4\n1-5\n6-5\nend-6\n1-2\n2-end\n"
             "3-start\n")

# must print ERROR and nothing else
ERRORS = {
    "empty input": "",
    "only a newline": "\n",
    "no ant count": ROOMS + LINKS,
    "0 ants": "0\n" + ROOMS + LINKS,
    "negative ants": "-3\n" + ROOMS + LINKS,
    "ants not a number": "3abc\n" + ROOMS + LINKS,
    "ants bigger than an int": "4294967298\n" + ROOMS + LINKS,
    "no rooms": "2\na-b\n",
    "no start": "2\na 0 0\n##end\nb 1 1\na-b\n",
    "no end": "2\n##start\na 0 0\nb 1 1\na-b\n",
    "start and end on the same room":
        "2\n##start\n##end\na 0 0\nb 1 1\na-b\n",
    "no links": "2\n" + ROOMS,
    "no path": "2\n" + ROOMS + "a-c\n",
    "empty line before the links": "2\n" + ROOMS + "\n" + LINKS,
    "bad line before the links": "2\n" + ROOMS + "garbage\n" + LINKS,
    "room name starting with L": "2\n" + ROOMS + "Lx 3 3\n" + LINKS,
    "room with an extra field": "2\n" + ROOMS + "d 3 3 3\n" + LINKS,
    "coordinate not an integer": "2\n" + ROOMS + "d 3 3x\n" + LINKS,
    "room after the links stops the reading":
        "2\n" + ROOMS + "a-c\nd 4 4\nc-b\n",
}

# name: (map, expected number of turns)
VALID = {
    "subject example 1": ("3\n" + EXAMPLE_1, 5),
    "subject example 2.1": ("2\n" + EXAMPLE_2, 3),
    "subject example 2.2": ("3\n" + EXAMPLE_2, 3),
    "subject example 3, 1 ant": ("1\n" + EXAMPLE_3, 3),
    "subject example 3, 4 ants": ("4\n" + EXAMPLE_3, 5),
    "comments and unknown commands":
        ("#hi\n2\n##foo\n" + ROOMS + "#x\n" + LINKS + "#end\n", 3),
    "bad line after enough links": ("2\n" + ROOMS + LINKS + "garbage\n", 3),
    "no newline at the end": ("2\n" + ROOMS + "a-c\nc-b", 3),
    "tube linking a room to itself": ("2\n" + ROOMS + "c-c\n" + LINKS, 3),
    "same tube twice": ("2\n" + ROOMS + LINKS + "c-a\n", 3),
}


def report(name, problem):
    results["KO" if problem else "ok"] += 1
    print("[%s] %s%s" % ("KO" if problem else "ok", name,
                         ": " + problem if problem else ""), flush=True)


def run(text, command=None):
    """Return (stdout, problem, seconds)."""
    begin = time.time()
    try:
        done = subprocess.run(command or [LEMIN], input=text.encode(),
                              stdout=subprocess.PIPE,
                              stderr=subprocess.PIPE, timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        return "", "still running after %ds" % TIMEOUT, TIMEOUT
    problem = ""
    if done.returncode < 0:
        problem = "killed by signal %d" % -done.returncode
    return done.stdout.decode(errors="replace"), problem, time.time() - begin


def parse(text):
    """Only used on valid maps, where room names contain no '-'."""
    ants, tubes, start, end, role = None, {}, None, None, None
    for line in text.split("\n"):
        if line in ("##start", "##end"):
            role = line
        elif line.startswith("#") or not line:
            continue
        elif ants is None:
            ants = int(line)
        elif " " in line:
            name = line.split()[0]
            tubes[name] = set()
            start = name if role == "##start" else start
            end = name if role == "##end" else end
            role = None
        elif "-" in line:
            a, b = line.split("-")
            tubes[a].add(b)
            tubes[b].add(a)
    return ants, tubes, start, end


def optimal(farm):
    """Fewest turns possible (min-cost flow, rooms split in two), or None."""
    ants, tubes, start, end = farm
    if end in tubes[start]:
        return 1
    index = {name: i for i, name in enumerate(tubes)}
    graph = [[] for _ in range(2 * len(index))]

    def edge(a, b, cap, cost):
        graph[a].append([b, cap, cost, len(graph[b])])
        graph[b].append([a, 0, -cost, len(graph[a]) - 1])

    for name, i in index.items():
        edge(2 * i, 2 * i + 1, INF if name in (start, end) else 1, 0)
        for other in tubes[name]:
            edge(2 * i + 1, 2 * index[other], 1, 1)
    source, sink = 2 * index[start] + 1, 2 * index[end]
    best, total, paths = None, 0, 0
    while True:
        dist = [INF] * len(graph)
        prev = [None] * len(graph)
        dist[source] = 0
        queue, queued = deque([source]), {source}
        while queue:
            node = queue.popleft()
            queued.discard(node)
            for i, (to, cap, cost, _) in enumerate(graph[node]):
                if cap and dist[node] + cost < dist[to]:
                    dist[to] = dist[node] + cost
                    prev[to] = (node, i)
                    if to not in queued:
                        queued.add(to)
                        queue.append(to)
        if dist[sink] == INF or (best is not None and dist[sink] > best):
            return best
        node = sink
        while node != source:
            node, i = prev[node]
            used = graph[node][i]
            used[1] -= 1
            graph[used[0]][used[3]][1] += 1
        total += dist[sink]
        paths += 1
        turns = (ants + total - 1) // paths
        best = turns if best is None else min(best, turns)


def replay(farm, output):
    """Return (number of turns, problem)."""
    ants, tubes, start, end = farm
    if output.strip() == "ERROR":
        return 0, "ERROR on a valid map"
    if "\n\n" not in output:
        return 0, "no empty line between the map and the moves"
    lines = output.split("\n\n", 1)[1].strip("\n").split("\n")
    where = {ant: start for ant in range(1, ants + 1)}
    for turn, line in enumerate(lines, 1):
        moved = set()
        for word in line.split(" "):
            match = re.fullmatch(r"L(\d+)-(\S+)", word)
            if not match:
                return turn, "turn %d: bad format %r" % (turn, word)
            ant, room = int(match.group(1)), match.group(2)
            if ant not in where or ant in moved:
                return turn, "turn %d: ant %d unknown or moved twice" % (
                    turn, ant)
            if room not in tubes[where[ant]]:
                return turn, "turn %d: no tube %s-%s" % (
                    turn, where[ant], room)
            where[ant] = room
            moved.add(ant)
        inside = [r for r in where.values() if r not in (start, end)]
        if len(inside) != len(set(inside)):
            return turn, "turn %d: two ants in the same room" % turn
    if any(room != end for room in where.values()):
        return len(lines), "some ants never reach the end"
    return len(lines), ""


def solve(text, expected):
    """Run lem-in on a valid map; return (problem, seconds, turns)."""
    output, problem, seconds = run(text)
    turns = 0
    if not problem:
        turns, problem = replay(parse(text), output)
    if not problem and turns > expected:
        problem = "%d turns instead of %d" % (turns, expected)
    return problem, seconds, turns


def random_map():
    rooms = random.randint(3, 40)
    text = "%d\n##start\nr0 0 0\n##end\nr1 1 1\n" % random.choice(
        [1, 2, 3, 5, 10, 30, 100])
    text += "".join("r%d %d 0\n" % (i, i) for i in range(2, rooms))
    for _ in range(random.randint(rooms, 3 * rooms)):
        a, b = random.sample(range(rooms), 2)
        if {a, b} != {0, 1}:
            text += "r%d-r%d\n" % (a, b)
    return text


def chain(ants, rooms):
    names = ["s"] + ["r%d" % i for i in range(rooms)] + ["e"]
    text = "%d\n##start\ns 0 0\n##end\ne 1 1\n" % ants
    text += "".join("%s 0 0\n" % name for name in names[1:-1])
    return text + "".join("%s-%s\n" % ab for ab in zip(names, names[1:]))


def test_errors():
    print("\n== Errors ==")
    for name, text in ERRORS.items():
        output, problem, _ = run(text)
        if not problem and output != "ERROR\n":
            problem = "ERROR expected"
        report(name, problem)


def test_valid():
    print("\n== Valid maps ==")
    for name, (text, expected) in VALID.items():
        report(name, solve(text, expected)[0])
    output, problem, _ = run("2\n" + ROOMS + LINKS)
    if not output.startswith("2\n" + ROOMS + LINKS + "\nL"):
        problem = problem or "the map must be printed before the moves"
    report("the map is printed first", problem)


def test_generator():
    print("\n== generator_linux ==")
    if not os.access(GENERATOR, os.X_OK):
        print("skipped: generator_linux not found or not executable")
        return
    for option in ("--flow-one", "--flow-ten", "--flow-thousand", "--big",
                   "--big-superposition"):
        text = run("", [GENERATOR, option])[0]
        required = int(re.search(r"required: *(\d+)", text).group(1))
        problem, seconds, turns = solve(text, required)
        if not problem and seconds > 3:
            problem = "too slow"
        report("%s (required %d, got %d, %.2fs)" % (
            option, required, turns, seconds), problem)


def test_random(count):
    seed = random.randrange(10 ** 6)
    random.seed(seed)
    print("\n== %d random maps (seed %d) ==" % (count, seed))
    failed, example = 0, None
    for _ in range(count):
        text = random_map()
        expected = optimal(parse(text))
        if expected is None:
            output, problem, _ = run(text)
            if not problem and output != "ERROR\n":
                problem = "ERROR expected, there is no path"
        else:
            problem = solve(text, expected)[0]
        if problem:
            failed += 1
            if example is None or len(text) < len(example[0]):
                example = (text, problem)
    report("random maps", "%d of %d failed" % (failed, count)
           if failed else "")
    if example:
        print("smallest failing map (%s):\n%s" % (example[1], example[0]))


def test_limits():
    print("\n== Many ants, long paths ==")
    for ants, rooms in ((50000, 3), (1, 6000), (4200, 4300)):
        _, problem, seconds = run(chain(ants, rooms))
        report("%d ants, %d rooms in a row (%.2fs)" % (ants, rooms, seconds),
               problem)


def test_leaks():
    print("\n== Leaks ==")
    if not shutil.which("valgrind"):
        print("skipped: valgrind not found")
        return
    valgrind = ["valgrind", "-q", "--leak-check=full",
                "--show-leak-kinds=all", "--errors-for-leak-kinds=all",
                "--error-exitcode=42", LEMIN]
    for name, text in (("valid map", "4\n" + EXAMPLE_3),
                       ("no path", ERRORS["no path"]),
                       ("no end", ERRORS["no end"]),
                       ("empty input", "")):
        done = subprocess.run(valgrind, input=text.encode(),
                              stdout=subprocess.DEVNULL,
                              stderr=subprocess.DEVNULL, timeout=60)
        report("valgrind, " + name, "leak or memory error"
               if done.returncode == 42 else "")


def test_visu():
    print("\n== Bonus ==")
    if not os.path.exists(VISU):
        print("skipped: visu-hex not found")
        return
    output, problem, _ = run(run("4\n" + EXAMPLE_3)[0], [VISU])
    if not problem and "\x1b[?25h" not in output:
        problem = "the cursor is not restored"
    report("visu-hex plays example 3", problem)


def main():
    if not os.path.exists(LEMIN):
        sys.exit("lem-in not found: run make first")
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 1000
    test_errors()
    test_valid()
    test_generator()
    test_random(count)
    test_limits()
    test_leaks()
    test_visu()
    print("\n%d ok, %d KO" % (results["ok"], results["KO"]))
    sys.exit(results["KO"] > 0)


if __name__ == "__main__":
    main()
