// SPDX-License-Identifier: GPL-3.0-or-later
#include "MacProbe.h"
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

static bool noChildren() {
    int status = 0;
    errno = 0;
    const auto child = waitpid(-1, &status, WNOHANG);
    if (child == -1 && errno == ECHILD) return true;
    std::cerr << "unreaped or running child: " << child << " errno=" << errno << "\n";
    while (waitpid(-1, &status, WNOHANG) > 0) {}
    return false;
}
#define CHECK(x) do { if (!(x)) { std::cerr << "failed: " #x "\n"; return 1; } } while (false)

int main(int argc, char** argv) {
    if (argc > 1) {
        const std::string mode(argv[1]);
        if (mode == "--emit") { std::cout << "probe-output\n"; return 0; }
        if (mode == "--empty") return 0;
        if (mode == "--failure") { std::cerr << "probe-error\n"; return 3; }
        if (mode == "--sleep") {
            close(STDOUT_FILENO);
            close(STDERR_FILENO);
            std::this_thread::sleep_for(std::chrono::seconds(30));
            return 0;
        }
        return 2;
    }
    using dual::detail::runMacProbe;
    CHECK(noChildren());
    for (int i = 0; i < 512; ++i) {
        auto result = runMacProbe({argv[0], "--emit"}, 2000);
        CHECK(result.completed && result.output == "probe-output\n");
        CHECK(noChildren());
    }
    std::cout << "512 output probes, no unreaped children\n";
    for (int i = 0; i < 64; ++i) {
        CHECK(runMacProbe({argv[0], "--empty"}, 2000).completed);
        auto failed = runMacProbe({argv[0], "--failure"}, 2000);
        CHECK(failed.completed && failed.output.contains("probe-error"));
        CHECK(noChildren());
    }
    std::cout << "128 empty/nonzero probes, no unreaped children\n";
    for (int i = 0; i < 64; ++i) {
        auto start = std::chrono::steady_clock::now();
        auto result = runMacProbe({argv[0], "--sleep"}, 20);
        CHECK(!result.completed && result.output.isEmpty());
        CHECK(std::chrono::steady_clock::now() - start < std::chrono::seconds(5));
        CHECK(noChildren());
    }
    std::cout << "64 timeouts killed and reaped\n";
    for (int i = 0; i < 64; ++i) {
        CHECK(!runMacProbe({}, 20).completed);
        CHECK(noChildren());
    }
    std::cout << "64 invalid starts, no children\n";
    // Exercise the same small-output native tools used by the production probes.
    for (int i = 0; i < 32; ++i) {
        CHECK(runMacProbe({"/usr/sbin/arp", "-n", "127.0.0.1"}, 2000).completed);
        CHECK(runMacProbe({"/sbin/ping", "-n", "-c", "1", "127.0.0.1"}, 2000).completed);
        CHECK(noChildren());
    }
    std::cout << "64 arp/ping probes, no unreaped children\n";
    CHECK(noChildren());
}
