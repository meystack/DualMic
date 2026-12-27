# Network probe child process lifecycle

On macOS, LAN identity detection runs an address-specific arp probe approximately every five seconds. Reading its output does not reap the process in the pinned JUCE implementation. Its POSIX destructor closes pipes without waiting for child termination, so returning after reading output leaves a zombie. The previous ping timeout branch also killed the process without waiting for it to terminate.

Both probes now use platform/MacProbe.h. The helper starts the command directly, waits for termination within the configured timeout, and then reads its small output. A timed-out process is killed and waited on before returning. Waiting first bounds processes that close their output stream but continue running. The helper is specific to small-output network probes. Do not use it for commands that can fill the stdout/stderr pipe before exiting.

The peer validation, on-link check, ARP parsing, and native command arguments remain unchanged. An ARP timeout produces no peer identity. No global SIGCHLD handler or JUCE vendor patch is introduced.

## Windows source review

platform/Windows.cpp uses InetPtonA, GetBestRoute, and SendARP directly. It creates no child process for peer identity detection, so the macOS reaping bug does not apply to that path. The shared discovery thread selects the platform implementation at build time.

The pinned JUCE Windows ChildProcess destructor closes the process, thread, and pipe handles if that API is used elsewhere. The periodic Windows peer check does not use it. Opening the settings folder via JUCE is a separate user-triggered action.

This change does not modify Windows source or claim a Windows runtime or memory-leak test. Existing Windows CI builds and routing tests remain enabled.

## Regression tests

The macOS-only mac_process_tests executable uses the same helper as the production probes. It checks waitpid(-1, WNOHANG) after calls and requires ECHILD, rejecting both exited-but-unreaped and still-running children.

Each run covers 512 output-producing processes, 64 empty processes, 64 nonzero exits, 64 forced timeout terminations, 64 rejected empty commands, and 32 pairs of the real arp and ping tools against loopback. That is 832 helper calls and 768 actual child processes. The timeout fixture closes stdout/stderr before sleeping, checking that EOF alone cannot make the helper return before reaping.

The old output-reading implementation fails this test on the first child. For an accumulation check, ten repetitions exercise 8320 calls and 7680 actual child processes.

```sh
cmake --build build-mac --target DualMic_Standalone policy_tests mac_route_tests mac_process_tests --parallel 3
ctest --test-dir build-mac --output-on-failure
ctest --test-dir build-mac -R '^mac_child_process_reaping$' --repeat until-fail:10 --output-on-failure
python3 tests/mac_sources.py -v
```

The normal macOS build script builds this test target before CTest, including in the macOS CI job. The process tests run without launching DualMic, changing audio devices, starting network discovery, or connecting to the paired Windows host. Native tool tests use loopback only. Rebuilding source does not update an already installed DualMic.app.
