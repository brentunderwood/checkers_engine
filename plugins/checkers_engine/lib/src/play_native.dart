import 'dart:ffi';

import 'package:ffi/ffi.dart';

import 'ffi.dart';

const kPlayMaxMoves = 256;
const kPlayMoveLen = 64;
const kPlayMaxFenLen = 256;

const kPlayBoardLen = 512;

class PlayNative {
  List<String> generateMoves(String fen) {
    final fenPtr = fen.toNativeUtf8();
    final movesPtr = calloc<Uint8>(kPlayMaxMoves * kPlayMoveLen);
    try {
      final count = nativePlayGenerateMoves(
        fenPtr,
        movesPtr.cast(),
        kPlayMaxMoves,
        kPlayMoveLen,
      );
      final moves = <String>[];
      for (var i = 0; i < count; i++) {
        final start = i * kPlayMoveLen;
        final bytes = movesPtr.asTypedList(kPlayMaxMoves * kPlayMoveLen);
        var end = start;
        while (end < start + kPlayMoveLen && bytes[end] != 0) {
          end++;
        }
        moves.add(String.fromCharCodes(bytes.sublist(start, end)));
      }
      return moves;
    } finally {
      calloc.free(fenPtr);
      calloc.free(movesPtr);
    }
  }

  String? makeMove(String fen, String move) {
    final fenPtr = fen.toNativeUtf8();
    final movePtr = move.toNativeUtf8();
    final outPtr = calloc<Uint8>(kPlayMaxFenLen);
    try {
      final ok = nativePlayMakeMove(
        fenPtr,
        movePtr,
        outPtr.cast(),
        kPlayMaxFenLen,
      );
      if (ok == 0) {
        return null;
      }
      final bytes = outPtr.asTypedList(kPlayMaxFenLen);
      var end = 0;
      while (end < kPlayMaxFenLen && bytes[end] != 0) {
        end++;
      }
      return String.fromCharCodes(bytes.sublist(0, end));
    } finally {
      calloc.free(fenPtr);
      calloc.free(movePtr);
      calloc.free(outPtr);
    }
  }

  void printFen(String fen) {
    final fenPtr = fen.toNativeUtf8();
    try {
      nativePlayPrintFen(fenPtr);
    } finally {
      calloc.free(fenPtr);
    }
  }

  String formatBoard(String fen) {
    final fenPtr = fen.toNativeUtf8();
    final outPtr = calloc<Uint8>(kPlayBoardLen);
    try {
      final ok = nativePlayFormatBoard(fenPtr, outPtr.cast(), kPlayBoardLen);
      if (ok == 0) {
        return '(invalid fen)';
      }
      final bytes = outPtr.asTypedList(kPlayBoardLen);
      var end = 0;
      while (end < kPlayBoardLen && bytes[end] != 0) {
        end++;
      }
      return String.fromCharCodes(bytes.sublist(0, end));
    } finally {
      calloc.free(fenPtr);
      calloc.free(outPtr);
    }
  }

  void printBoard(String fen) {
    final board = formatBoard(fen);
    // ignore: avoid_print
    print('Board:\n$board');
  }
}
