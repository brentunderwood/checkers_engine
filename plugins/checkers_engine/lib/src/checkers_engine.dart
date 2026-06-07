import 'dart:async';
import 'dart:isolate';

import 'package:ffi/ffi.dart';
import 'package:flutter/foundation.dart';

import 'checkers_engine_state.dart';
import 'ffi.dart';

class CheckersEngineNative {
  final int _handle;
  final _state = _EngineStateNotifier();
  final _stdoutController = StreamController<String>.broadcast();
  final _mainPort = ReceivePort();
  final _stdoutPort = ReceivePort();

  late final StreamSubscription<dynamic> _mainSubscription;
  late final StreamSubscription<dynamic> _stdoutSubscription;

  CheckersEngineNative._(this._handle) {
    _mainSubscription = _mainPort.listen((message) {
      _cleanUp(message is int ? message : 1);
    });

    _stdoutSubscription = _stdoutPort.listen((message) {
      if (message is String) {
        _stdoutController.add(message);
      }
    });

    compute(_spawnIsolates, [_handle, _mainPort.sendPort, _stdoutPort.sendPort])
        .then((success) {
      _state.value = success ? CheckersEngineState.ready : CheckersEngineState.error;
    }, onError: (_) {
      _cleanUp(1);
    });
  }

  factory CheckersEngineNative() {
    final handle = nativeCreate();
    if (handle == 0) {
      throw StateError('Failed to create native checkers engine.');
    }
    return CheckersEngineNative._(handle);
  }

  ValueListenable<CheckersEngineState> get state => _state;
  Stream<String> get stdout => _stdoutController.stream;

  set stdin(String line) {
    if (_state.value != CheckersEngineState.ready) {
      throw StateError('Engine is not ready (${_state.value}).');
    }
    final pointer = '$line\n'.toNativeUtf8();
    nativeStdinWrite(_handle, pointer);
    calloc.free(pointer);
  }

  void dispose() {
    if (_state.value == CheckersEngineState.ready) {
      stdin = 'quit';
    } else {
      nativeDispose(_handle);
      _cleanUp(0);
    }
  }

  void _cleanUp(int exitCode) {
    if (!_stdoutController.isClosed) {
      _stdoutController.close();
    }
    _mainSubscription.cancel();
    _stdoutSubscription.cancel();
    nativeDispose(_handle);
    _state.value =
        exitCode == 0 ? CheckersEngineState.disposed : CheckersEngineState.error;
  }
}

class _EngineStateNotifier extends ChangeNotifier
    implements ValueListenable<CheckersEngineState> {
  CheckersEngineState _value = CheckersEngineState.starting;

  @override
  CheckersEngineState get value => _value;

  set value(CheckersEngineState next) {
    if (_value == next) return;
    _value = next;
    notifyListeners();
  }
}

void _isolateMain(List<dynamic> args) {
  final handle = args[0] as int;
  final mainPort = args[1] as SendPort;
  final exitCode = nativeMain(handle);
  mainPort.send(exitCode);
}

void _isolateStdout(List<dynamic> args) {
  final handle = args[0] as int;
  final stdoutPort = args[1] as SendPort;
  var previous = '';

  while (true) {
    final pointer = nativeStdoutRead(handle);
    if (pointer.address == 0) {
      return;
    }

    final data = previous + pointer.toDartString();
    final lines = data.split('\n');
    previous = lines.removeLast();

    for (final line in lines) {
      stdoutPort.send(line);
    }
  }
}

Future<bool> _spawnIsolates(List<dynamic> args) async {
  final handle = args[0] as int;
  final mainPort = args[1] as SendPort;
  final stdoutPort = args[2] as SendPort;

  await Isolate.spawn(_isolateStdout, [handle, stdoutPort]);
  await Isolate.spawn(_isolateMain, [handle, mainPort]);
  return true;
}
