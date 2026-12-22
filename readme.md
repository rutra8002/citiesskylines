# Intersection Simulation

A terminal simulation of a four-way intersection with traffic lights, written in C with ncurses.

## Build and run

```
cmake -S . -B build
cmake --build build
cd build
./sim
```

## Controls

| Key | Action                |
|-----|-----------------------|
| `n` | next step             |
| `a` | auto mode             |
| `p` | pause                 |
| `s` | save state            |
| `l` | load state            |
| `q` | quit and show summary |

Arrows show where each car is going. Yellow cars are emergency vehicles, which get priority at the lights.

## Scenario files

Put scenario files in `scenarios` folder inside the build directory. Example:

```
north_lanes: 2
south_lanes: 2
east_lanes: 1
west_lanes: 1
light_duration: 67
north_traffic: 0.67
0 north 1
67 east 1 emergency
```

- `<approach>_lanes` is required for all four approaches (1–10, integer, can break with higher values on small terminals).
- `light_duration` is the number of steps per green phase (1–100, default 10, integer).
- `<approach>_traffic` is the chance of a random car on each step (0–1, float).
- `<step> <approach> <lane> [emergency]` adds one car. Lanes are numbered from 1.