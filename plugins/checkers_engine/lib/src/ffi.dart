import 'dart:ffi';
import 'dart:io';

import 'package:ffi/ffi.dart';

final DynamicLibrary _nativeLib = Platform.isAndroid
    ? DynamicLibrary.open('libcheckers_engine.so')
    : DynamicLibrary.process();

final int Function() nativeCreate = _nativeLib
    .lookup<NativeFunction<Int64 Function()>>('checkers_engine_create')
    .asFunction();

final int Function(int) nativeMain = _nativeLib
    .lookup<NativeFunction<Int32 Function(Int64)>>('checkers_engine_main')
    .asFunction();

final int Function(int, Pointer<Utf8>) nativeStdinWrite = _nativeLib
    .lookup<NativeFunction<IntPtr Function(Int64, Pointer<Utf8>)>>(
      'checkers_engine_stdin_write',
    )
    .asFunction();

final Pointer<Utf8> Function(int) nativeStdoutRead = _nativeLib
    .lookup<NativeFunction<Pointer<Utf8> Function(Int64)>>(
      'checkers_engine_stdout_read',
    )
    .asFunction();

final int Function(int) nativeDispose = _nativeLib
    .lookup<NativeFunction<Int32 Function(Int64)>>('checkers_engine_dispose')
    .asFunction();

final int Function(Pointer<Utf8>, Pointer<Utf8>, int, int) nativePlayGenerateMoves =
    _nativeLib
        .lookup<
            NativeFunction<
                Int32 Function(Pointer<Utf8>, Pointer<Utf8>, Int32, Int32)
            >
        >('checkers_play_generate_moves')
        .asFunction();

final int Function(Pointer<Utf8>, Pointer<Utf8>, Pointer<Utf8>, int)
    nativePlayMakeMove = _nativeLib
        .lookup<
            NativeFunction<
                Int32 Function(Pointer<Utf8>, Pointer<Utf8>, Pointer<Utf8>, Int32)
            >
        >('checkers_play_make_move')
        .asFunction();

final void Function(Pointer<Utf8>) nativePlayPrintFen = _nativeLib
    .lookup<NativeFunction<Void Function(Pointer<Utf8>)>>(
      'checkers_play_print_fen',
    )
    .asFunction();

final int Function(Pointer<Utf8>, Pointer<Utf8>, int) nativePlayFormatBoard =
    _nativeLib
        .lookup<
            NativeFunction<
                Int32 Function(Pointer<Utf8>, Pointer<Utf8>, Int32)
            >
        >('checkers_play_format_board')
        .asFunction();
