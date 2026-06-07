import 'dart:async';

import 'package:checkers_engine_native/checkers_engine_native.dart';

const kDefaultFen = '1-12/21-32/-/- b - 0 1';

class EngineClient {
  CheckersEngineNative? _engine;
  StreamSubscription<String>? _stdoutSub;
  final _logController = StreamController<String>.broadcast();

  Stream<String> get logLines => _logController.stream;
  bool get isReady => _engine?.state.value == CheckersEngineState.ready;

  Future<void> warmUp() async {
    if (_engine != null) {
      return;
    }

    _engine = CheckersEngineNative();
    _stdoutSub = _engine!.stdout.listen((line) => _append('<< $line'));

    await _waitForReady();
    _send('uci');
    await _waitForLine('uciok');
    _send('isready');
    await _waitForLine('readyok');
    _send('setoption name MultiPV value 256');
    _send('isready');
    await _waitForLine('readyok');
    _append('Engine warm and ready.');
  }

  Future<void> analyze(String fen, {int depth = 8}) async {
    await warmUp();

    _append('Analyzing: $fen');
    _send('ucinewgame');
    _send('isready');
    await _waitForLine('readyok');
    _send('position fen $fen');
    _send('go depth $depth');

    await _waitForLine('bestmove');
    _append('Analysis complete.');
  }

  Future<void> dispose() async {
    await _stdoutSub?.cancel();
    _stdoutSub = null;
    _engine?.dispose();
    _engine = null;
  }

  void _send(String command) {
    _append('>> $command');
    _engine?.stdin = command;
  }

  void _append(String line) {
    if (!_logController.isClosed) {
      _logController.add(line);
    }
  }

  Future<void> _waitForReady() async {
    final engine = _engine!;
    for (var i = 0; i < 120; i++) {
      if (engine.state.value == CheckersEngineState.ready) {
        return;
      }
      await Future<void>.delayed(const Duration(milliseconds: 100));
    }
    throw StateError('Engine did not become ready.');
  }

  Future<void> _waitForLine(String token) async {
    final completer = Completer<void>();
    late final StreamSubscription<String> sub;
    sub = _engine!.stdout.listen((line) {
      if (line.contains(token)) {
        if (!completer.isCompleted) {
          completer.complete();
        }
        sub.cancel();
      }
    });
    await completer.future.timeout(const Duration(seconds: 30));
  }
}
