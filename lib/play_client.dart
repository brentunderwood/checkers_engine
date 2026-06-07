import 'dart:math';

import 'package:checkers_engine_native/checkers_engine_native.dart';

import 'engine_client.dart';

class PlayClient {
  PlayClient({Random? random}) : _random = random ?? Random();

  final Random _random;
  final _play = PlayNative();

  List<String> generateMoves(String fen) => _play.generateMoves(fen);

  String? makeMove(String fen, String move) => _play.makeMove(fen, move);

  void printFen(String fen) => _play.printFen(fen);

  String formatBoard(String fen) => _play.formatBoard(fen);

  void printBoard(String fen) => _play.printBoard(fen);

  /// Generates legal moves, picks one at random, applies it, and logs each step.
  /// Returns the log lines written during the simulation.
  List<String> runRandomMoveLoop(String startingFen) {
    final log = <String>[];
    var fen = startingFen.trim();

    while (true) {
      log.add('FEN: $fen');
      printFen(fen);

      final board = formatBoard(fen);
      log.add('Board:');
      log.add(board);
      printFen(fen);

      final moves = generateMoves(fen);
      log.add('Legal moves (${moves.length}): ${moves.join(', ')}');
      if (moves.isEmpty) {
        log.add('No legal moves. Stopping.');
        break;
      }

      final selected = moves[_random.nextInt(moves.length)];
      log.add('Selected move: $selected');

      if (selected == '*') {
        final next = makeMove(fen, selected);
        if (next == null) {
          log.add('Failed to apply pass move (*). Stopping.');
          break;
        }
        fen = next;
        continue;
      }

      final next = makeMove(fen, selected);
      if (next == null) {
        log.add('Failed to apply move $selected. Stopping.');
        break;
      }
      fen = next;
    }

    return log;
  }
}

const kDefaultPlayFen = kDefaultFen;
