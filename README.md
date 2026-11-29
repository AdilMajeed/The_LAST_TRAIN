# The Last Train - Programming Fundamentals Project

CS-1002: Programming Fundamentals (AI & DS)

Deterministic text-based rescue simulation in C++17 using procedural programming
(primitive types + multi-dimensional arrays; no OOP classes).

## Folder layout
- `include/` — modular headers (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`)
- `src/core/` — core logic implementations
- `data/` — `building.txt`, `initial-state.txt`, and test input scripts
- `out/` — runtime outputs: `savegame.txt`, `game_summary.txt`
- `docs/` — `Project_Diagram.jpg`, `Flowchart.png`, `ConsoleUI.png`

## Build (g++ C++17)
Run these commands from the project root (the folder that contains `include/`, `src/`, `data/`, `out/`, `docs/`):

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

## How to play
1. Start the program.
2. Enter starting floor and room, for example: `1 2`
3. Use commands:
   - `move f r`
   - `inspect`
   - `collect X`
   - `use X`
   - `unlock 427`
   - `save`
   - `load`
   - `quit`

## Verify deterministic file outputs
1. Build with the command above.
2. Run a full victory script:
   ```bash
   ./last_train < data/test_win.txt
   ```
3. Open `out/game_summary.txt` and check:
   - `RESULT: VICTORY`
   - `SCORE: 520`
4. Run the same command again. The summary values should match (deterministic).
5. Pause/resume check:
   ```bash
   ./last_train < data/test_save_resume.txt
   ./last_train < data/test_load_continue.txt
   ```
   Confirm `out/savegame.txt` exists and load restores the saved state.

## Notes
- Energy and Time are clamped 0–100.
- This project uses `INITIAL_TIME = 100` / `MAX_TIME = 100` so the full 520-point win route is reachable.
- Sample completed outputs are included under `out/` for submission.
