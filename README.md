# checkers_engine

C checkers engine with four modules — **play**, **search**, **evaluate**, and **framework** — plus a Flutter FFI plugin and test harness app.

## Layout

```
checkers_engine/
├── native/
│   ├── include/ascent/
│   │   ├── framework/     # UCI, FFI, engine orchestration (implemented)
│   │   ├── play/          # move gen, FEN, make/unmake (stub)
│   │   ├── search/        # alpha-beta MultiPV (stub)
│   │   └── evaluate/      # static eval (stub)
│   └── src/
│       ├── framework/
│       ├── play/
│       ├── search/
│       └── evaluate/
├── plugins/checkers_engine/   # Flutter FFI plugin → libcheckers_engine.so
└── lib/                       # Test harness (FEN + Analyze)
```

## Module boundaries

| Module | Responsibility | Status |
|--------|----------------|--------|
| **play** | FEN, legal moves, make/unmake | Stub (`play_generate_moves` returns 0) |
| **search** | Alpha-beta, MultiPV, full PV lines | Stub (framework calls it; emits when moves exist) |
| **evaluate** | Centipawn scoring (first-player POV) | Stub (returns 0) |
| **framework** | UCI protocol, FFI pipes, orchestration | **Functional** |

## UCI / ascent_games compatibility

Same surface as the Stockfish plugin:

- `checkers_engine_create`, `_main`, `_stdin_write`, `_stdout_read`, `_dispose`
- Commands: `uci`, `isready`, `ucinewgame`, `position fen`, `go depth|movetime|infinite`, `stop`, `quit`
- Output: Stockfish-style `info` lines with `multipv`, `score cp`, `nodes`, `time`, full `pv`; then `bestmove`

MultiPV is always enabled (default 256 = all legal root moves once `play` is implemented).

## Run on phone (test harness)

```bash
cd checkers_engine
flutter pub get
flutter run   # Android or iOS device/emulator
```

The app warms the engine on startup (`uci` / `isready`), then lets you enter a FEN and tap **Analyze**. Engine stdout appears in the log panel.

## Wire into ascent_games

1. Copy or reference `plugins/checkers_engine` in ascent_games `pubspec.yaml` (same pattern as `plugins/stockfish`).
2. Implement `CheckersEngine extends GameEngine` in Dart, mirroring `StockfishEngine` / `engine_io.dart`.
3. Fill in `native/src/play`, `search`, and `evaluate` — framework needs no changes.

## Implementing play / search / evaluate

Edit one module at a time:

1. **`native/src/play/play.c`** — `play_generate_moves()` must return all legal moves as UCI strings (`11-15`, `19-26-19`, …).
2. **`native/src/evaluate/evaluate.c`** — `evaluate_position()` returns centipawns from first player's perspective.
3. **`native/src/search/search.c`** — replace stub loop with alpha-beta; emit full PV per root move; sort for MultiPV.

The framework calls: `play_generate_moves` → `search_analyze` (uses `evaluate`) → UCI `info` / `bestmove`.
