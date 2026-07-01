# Kolkata Metro Route Planner

A C++ command-line tool that finds the **shortest**, **fastest**, and **cheapest** routes between any two stations on the Kolkata Metro network (Green, Purple, Orange, and Blue lines), using the network's official fare charts as the source of truth for pricing.

Three different route types are computed because they don't always agree — a route with the fewest stations isn't always the cheapest, and the cheapest isn't always the quickest.

```
Enter source station code (e.g. SVSA): SVSA
Enter destination station code (e.g. KKVS): KKVS

--- SHORTEST ROUTE (fewest stations) ---
Salt Lake Sector V (SVSA) --[GREEN]--> ... --[BLUE]--> Kavi Subhash (KKVS)
Stations travelled : 22
Interchanges        : 1
Estimated time      : 73 min
Fare                : Rs 45
```

## Project structure

```
kolkata-metro-planner/
├── src/
│   ├── main.cpp     # CLI entry point - menu, input handling, prints results
│   ├── graph.h       # Graph class declaration (the public API)
│   └── graph.cpp     # Graph class implementation (data loading, fare tables, algorithms)
├── data/
│   └── stations.txt  # Station master data (code, name, line, sequence)
├── Makefile
├── LICENSE
└── README.md
```

## Building & running

Requires a C++17-capable compiler (g++, clang++, or MSVC).

```bash
make          # builds ./metro_planner
make run      # builds (if needed) and runs it
```

or manually:

```bash
g++ -std=c++17 -O2 -o metro_planner src/main.cpp src/graph.cpp
./metro_planner
```

> **Important:** run the executable from the repo root. It loads `data/stations.txt` using a relative path, so it needs to find that folder next to where you launch it from.

If your compiler is older than GCC 7 (no C++17 structured-binding support), try `-std=c++14` — the code doesn't rely on any C++17-only syntax.

## How it works

### 1. Data model (`data/stations.txt`)

Each row is `CODE,FULL_NAME,LINE,SEQUENCE_INDEX`, e.g.:

```
KESP,Esplanade,GREEN,3
KESP,Esplanade,BLUE,11
```

Interchange stations (like Esplanade, which sits on both the Green and Blue lines) appear as **two rows** — one per line, each with its position in that line's travel order. That's the only signal the program needs to recognize a transfer point; no special-casing required elsewhere in the code.

### 2. Two internal graphs (`graph.cpp`)

The planner builds two separate weighted graphs from that data, because the three route types need fundamentally different information:

| Graph | Built from | Edges represent | Used for |
|---|---|---|---|
| **Physical graph** | `data/stations.txt` sequence order | Two *physically adjacent* stations on the same line | Shortest route, fastest route |
| **Fare graph** | Hardcoded fare tables in `graph.cpp` | A *direct fare* between **any two** stations on the same line (from the official chart) | Cheapest route |

The fare graph deliberately isn't just "adjacent stations + fares" — the published fare charts are zone-based, not additive (e.g. a 3-station hop can cost less than the sum of its individual 1-station hops). So each line's fare table is loaded as a **complete graph**: every station connects directly to every other station on that line, weighted exactly as published. This is why the fare tables are transcribed as fixed matrices in `graph.cpp` rather than derived from the station list.

### 3. Three algorithms, three answers

| Route | Algorithm | Graph | Optimizes for |
|---|---|---|---|
| Shortest | BFS (breadth-first search) | Physical | Fewest stations passed through |
| Fastest | Dijkstra over `(station, line)` states | Physical | Minimum total time, including a penalty for changing lines |
| Cheapest | Dijkstra | Fare | Minimum total fare (₹) |

**Why "fastest" needs `(station, line)` pairs, not just stations:** a plain Dijkstra over stations alone can't tell whether you arrived via the Green line or the Blue line, so it can't correctly charge a transfer penalty. By treating each *(station, line)* combination as its own node, the algorithm can charge:
- **3 minutes** per hop between adjacent stations on the same line
- **7 minutes** extra whenever the path switches lines at an interchange station

This lets it correctly prefer, say, a route with one clean interchange over one that's a station or two shorter but forces an awkward line change.

### 4. Path reconstruction

Each search keeps a "parent" map while it runs — for every station it settles, it remembers which station it came from. Once the destination is reached, the code walks backward from destination to source and reverses the result to get the final path. `Graph::printRoute()` then walks that list to print station names, the line used per leg, total stops, interchanges, time, and fare.

### 5. `main.cpp` — the glue

`main.cpp` doesn't know anything about graphs or algorithms — it just loads the station file, builds the graph, shows a menu, and calls `findShortestRoute()`, `findFastestRoute()`, and `findCheapestRoute()` on your input. That separation (interface in `graph.h`, logic in `graph.cpp`) means the algorithm internals can change without ever touching the CLI.

## Data & assumptions

- **Fare data** is transcribed directly from the official Kolkata Metro fare charts for the Green, Purple, Orange, and Blue lines.
- **Green line bridge:** the Green line's fare data is published as two separate tables (Howrah Maidan–Esplanade, and Sector V–Sealdah). No direct fare is published for the Esplanade↔Sealdah link between them, so it's estimated at ₹5 — the minimum single-hop tier used everywhere else in the chart. This is flagged with a comment in `graph.cpp`.
- **Timing model:** no official timetable was available, so travel time is estimated at 3 min/hop plus a 7 min interchange penalty. These constants live at the top of `graph.h` (`TIME_PER_HOP`, `INTERCHANGE_PENALTY`) and can be tuned.
- **Purple Line gap:** as currently modeled, the Purple Line (Joka–Majerhat) doesn't connect to the rest of the network — the real network extends it to Esplanade/BBD Bag, but no fare data for that stretch was available yet. Queries between Purple Line stations and the rest of the network will correctly report "no route found" until that data is added.
- **Orange Line gap:** similarly, only Kavi Subhash–Hemanta Mukhopadhyay is modeled; the Airport extension isn't included yet.

## Possible extensions

- Add the missing Purple Line (Majerhat–Esplanade–BBD Bag) and Orange Line (Airport) segments once fare data is available.
- Load fare tables from a data file instead of hardcoding them in `graph.cpp`, for easier updates.
- Add a "fewest interchanges" route type.
- Wrap the `Graph` class in a small web API or GUI front-end.

## License

MIT — see [LICENSE](LICENSE).
