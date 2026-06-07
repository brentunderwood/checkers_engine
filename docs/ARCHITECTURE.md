# Architecture

## Goal

Native **C** checkers engine with a **UCI subset** over FFI, consumable by ascent_games the same way chess uses Stockfish today.

Stockfish has been removed. The reusable pieces from that plugin were the **pipe + isolate + stdin/stdout** pattern; all chess logic is gone.

## Layout

```
checkers_engine/
├── native/                         # Pure C engine (shared by Android + iOS)
│   ├── include/ascent/
│   │   ├── framework/              # types, engine, uci, ffi
│   │   ├── play/                   # board + movegen (replace stub here)
│   │   ├── search/                 # alpha-beta + pruning hooks
│   │   └── evaluate/               # eval (random placeholder today)
│   └── src/                        # implementations
├── plugins/checkers_engine/        # Flutter FFI plugin
│   ├── lib/                        # Dart isolates + FFI bindings
│   └── android/CMakeLists.txt      # builds libcheckers_engine.so
├── lib/
│   ├── main.dart                   # harness UI
│   └── engine_client.dart          # warm-up + analyze helper
└── docs/
```

## Data flow

```
Harness / future CheckersEngine (Dart)
    │  UCI strings: uci, position fen, go depth …
    ▼
CheckersEngineNative (Dart FFI + isolates)
    ▼
native/src/framework/ffi.c          pipe I/O
    ▼
native/src/framework/uci.c          command loop
    ▼
native/src/framework/engine.c       session state
    ├── play.c                      FEN + movegen
    ├── search.c                    alpha-beta search
    └── evaluate.c                  leaf scoring
```

## What to replace for real checkers

| Module | File | Today | Next step |
|--------|------|-------|-----------|
| Movegen | `native/src/play/play.c` | 4 stub moves | Real checkers rules + ascent FEN parsing |
| Eval | `native/src/evaluate/evaluate.c` | Hash-based pseudo-random [0,1] | Hand-tuned or ML eval |
| Search | `native/src/search/search.c` | Alpha-beta + LMR stub + TODOs for TT/null/futility | Port additional Stockfish pruning as needed |
| UCI | `native/src/framework/uci.c` | Subset for ascent_games | Extend only if ascent needs more commands |

## ascent_games integration (later)

Implement `EngineContract` in Dart (see `lib/core/engine_contract.dart` when added) mirroring chess `engine_io.dart`: parse `info` / `bestmove`, map eval POV, wire `CheckersModule.createGameEngine()`.

## Testing

- Device: `flutter run` → Analyze with default FEN → expect `<< uciok`, `<< info …`, `<< bestmove 11-15` (stub movegen)
- VM: `flutter test` (widget smoke only; no native engine on desktop)
