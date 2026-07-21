#include <iostream>
#include <string>

#include "kalman_analyzer/fetch.hpp"
#include "kalman_analyzer/report.hpp"
#include "kalman_analyzer/smooth.hpp"

namespace {

void usage() {
    std::cerr
        << "Usage:\n"
        << "  kalman_analyzer fetch --base-url <url> --out-dir <path>\n"
        << "  kalman_analyzer smooth --cache-dir <path> --out-dir <path>\n"
        << "  kalman_analyzer report --cache-dir <path> --smooth-dir <path> --out <file>\n";
}

std::string flag_value(int argc, char **argv, const std::string &flag) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (flag == argv[i]) {
            return argv[i + 1];
        }
    }
    return "";
}

}  // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        usage();
        return 2;
    }
    const std::string cmd = argv[1];
    if (cmd == "fetch") {
        const auto base = flag_value(argc, argv, "--base-url");
        const auto out = flag_value(argc, argv, "--out-dir");
        if (base.empty() || out.empty()) {
            usage();
            return 2;
        }
        return kalman_analyzer::run_fetch(base, out);
    }
    if (cmd == "smooth") {
        const auto cache = flag_value(argc, argv, "--cache-dir");
        const auto out = flag_value(argc, argv, "--out-dir");
        if (cache.empty() || out.empty()) {
            usage();
            return 2;
        }
        return kalman_analyzer::run_smooth(cache, out);
    }
    if (cmd == "report") {
        const auto cache = flag_value(argc, argv, "--cache-dir");
        const auto smooth = flag_value(argc, argv, "--smooth-dir");
        const auto out = flag_value(argc, argv, "--out");
        if (cache.empty() || smooth.empty() || out.empty()) {
            usage();
            return 2;
        }
        return kalman_analyzer::run_report(cache, smooth, out);
    }
    usage();
    return 2;
}
