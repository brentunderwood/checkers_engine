import 'dart:async';
import 'dart:math';

import 'package:flutter/material.dart';

import 'engine_client.dart';
import 'play_client.dart';

void main() {
  runApp(const CheckersEngineHarnessApp());
}

class CheckersEngineHarnessApp extends StatelessWidget {
  const CheckersEngineHarnessApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Checkers Engine Harness',
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(seedColor: Colors.brown),
        useMaterial3: true,
      ),
      home: const HarnessScreen(),
    );
  }
}

class HarnessScreen extends StatefulWidget {
  const HarnessScreen({super.key});

  @override
  State<HarnessScreen> createState() => _HarnessScreenState();
}

class _HarnessScreenState extends State<HarnessScreen> {
  final _client = EngineClient();
  final _playClient = PlayClient(random: Random());
  final _fenController = TextEditingController(text: kDefaultFen);
  final _scrollController = ScrollController();
  final _log = <String>[];

  bool _busy = false;
  bool _engineReady = false;
  String _status = 'Warming engine...';
  StreamSubscription<String>? _logSub;

  @override
  void initState() {
    super.initState();
    _logSub = _client.logLines.listen((line) {
      setState(() {
        _log.add(line);
      });
      _scrollToEnd();
    });
    _warmEngine();
  }

  @override
  void dispose() {
    _logSub?.cancel();
    _client.dispose();
    _fenController.dispose();
    _scrollController.dispose();
    super.dispose();
  }

  Future<void> _warmEngine() async {
    setState(() {
      _busy = true;
      _status = 'Warming engine...';
    });
    try {
      await _client.warmUp();
      setState(() {
        _engineReady = true;
        _status = 'Engine ready';
      });
    } catch (e) {
      setState(() => _status = 'Engine error: $e');
    } finally {
      setState(() => _busy = false);
    }
  }

  Future<void> _analyze() async {
    setState(() {
      _busy = true;
      _status = 'Analyzing...';
    });
    try {
      await _client.analyze(_fenController.text.trim());
      setState(() => _status = 'Done');
    } catch (e) {
      setState(() => _status = 'Error: $e');
    } finally {
      setState(() => _busy = false);
      _scrollToEnd();
    }
  }

  Future<void> _testPlay() async {
    setState(() {
      _busy = true;
      _status = 'Running play test...';
    });
    try {
      final lines = _playClient.runRandomMoveLoop(_fenController.text.trim());
      setState(() {
        _log.addAll(lines);
        _status = 'Play test complete (${lines.length} log lines)';
      });
    } catch (e) {
      setState(() => _status = 'Play test error: $e');
    } finally {
      setState(() => _busy = false);
      _scrollToEnd();
    }
  }

  void _scrollToEnd() {
    WidgetsBinding.instance.addPostFrameCallback((_) {
      if (!_scrollController.hasClients) return;
      _scrollController.jumpTo(_scrollController.position.maxScrollExtent);
    });
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('Checkers Engine Harness'),
      ),
      body: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          Padding(
            padding: const EdgeInsets.all(12),
            child: Text(_status),
          ),
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 12),
            child: TextField(
              controller: _fenController,
              decoration: const InputDecoration(
                labelText: 'FEN',
                border: OutlineInputBorder(),
              ),
              minLines: 1,
              maxLines: 3,
            ),
          ),
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 12),
            child: Row(
              children: [
                Expanded(
                  child: FilledButton(
                    onPressed: (_busy || !_engineReady) ? null : _analyze,
                    child: const Text('Analyze'),
                  ),
                ),
                const SizedBox(width: 12),
                Expanded(
                  child: OutlinedButton(
                    onPressed: _busy ? null : _testPlay,
                    child: const Text('Test Play'),
                  ),
                ),
              ],
            ),
          ),
          const Padding(
            padding: EdgeInsets.fromLTRB(12, 0, 12, 4),
            child: Text('Engine output', style: TextStyle(fontWeight: FontWeight.bold)),
          ),
          Expanded(
            child: Container(
              margin: const EdgeInsets.all(12),
              padding: const EdgeInsets.all(8),
              decoration: BoxDecoration(
                border: Border.all(color: Colors.grey.shade400),
                borderRadius: BorderRadius.circular(8),
                color: Colors.grey.shade100,
              ),
              child: ListView.builder(
                controller: _scrollController,
                itemCount: _log.length,
                itemBuilder: (context, index) {
                  return SelectableText(
                    _log[index],
                    style: const TextStyle(fontFamily: 'monospace', fontSize: 12),
                  );
                },
              ),
            ),
          ),
        ],
      ),
    );
  }
}
