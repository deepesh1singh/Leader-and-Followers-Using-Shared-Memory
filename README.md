# Leader and Followers Using Shared Memory

This project implements a **leader-follower coordination model** using System V shared memory and multiple processes in C++.

The leader and followers run as separate programs:

- `leader.cpp` creates and initializes shared memory.
- `follower.cpp` spawns follower processes that join the shared memory segment and participate turn-by-turn.

The system repeatedly generates numbers, prints sums, and terminates when a duplicate sum appears.

---

## Build

No `Makefile` is included in this assignment, so compile manually:

```bash
g++ -std=c++17 -Wall -o leader leader.cpp
g++ -std=c++17 -Wall -o follower follower.cpp
```

---

## Run

Open two terminals in the same directory.

### Terminal 1 (start leader first)

```bash
./leader 5
```

### Terminal 2 (start follower manager)

```bash
./follower 5
```

Both commands should use the same follower count.

---