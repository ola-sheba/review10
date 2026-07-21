#include "kalman_analyzer/report.hpp"
#include "kalman_analyzer/util.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <numeric>
#include <vector>

namespace fs = std::filesystem;

namespace kalman_analyzer {
namespace {

constexpr double Z_THRESHOLD = 3.0;
constexpr int MIN_CONSECUTIVE = 3;

}  // namespace

int run_report(const std::string &cache_dir, const std::string &smooth_dir,
               const std::string &out_path) {
    try {
        std::vector<nlohmann::json> run_rows;
        int runs_with = 0;
        int total_points = 0;
        int total_runs = 0;
        std::string worst_run_id;
        double worst_max_abs_z = -1.0;

        for (const auto &entry : fs::directory_iterator(cache_dir)) {
            if (!entry.is_regular_file()) {
                continue;
            }
            const std::string name = entry.path().filename().string();
            if (name == "manifest.json" || name.rfind("run_", 0) != 0 ||
                entry.path().extension() != ".json") {
                continue;
            }
            const auto cache = nlohmann::json::parse(std::ifstream(entry.path()));
            const std::string rid = cache.at("run_id").get<std::string>();
            const auto smooth =
                nlohmann::json::parse(std::ifstream(fs::path(smooth_dir) / (rid + ".json")));
            const auto &t = cache.at("series").at("t");
            const auto &y = cache.at("series").at("y");
            const auto &steps = smooth.at("timesteps");
            const size_t n = y.size();
            std::vector<double> residuals(n);
            for (size_t i = 0; i < n; ++i) {
                residuals[i] = y.at(i).get<double>() - steps.at(i).at("position").get<double>();
            }
            const double mean =
                std::accumulate(residuals.begin(), residuals.end(), 0.0) / static_cast<double>(n);
            double var = 0.0;
            for (double r : residuals) {
                const double d = r - mean;
                var += d * d;
            }
            var /= static_cast<double>(n);
            const double std = std::sqrt(var);
            std::vector<double> z(n);
            double max_abs_z = 0.0;
            for (size_t i = 0; i < n; ++i) {
                z[i] = (std == 0.0) ? 0.0 : (residuals[i] - mean) / std;
                max_abs_z = std::max(max_abs_z, std::abs(z[i]));
            }
            nlohmann::json intervals = nlohmann::json::array();
            int start = -1;
            for (size_t i = 0; i < n; ++i) {
                if (std::abs(z[i]) > Z_THRESHOLD) {
                    if (start < 0) {
                        start = static_cast<int>(i);
                    }
                } else {
                    if (start >= 0 && static_cast<int>(i) - start >= MIN_CONSECUTIVE) {
                        intervals.push_back({
                            {"start_index", start},
                            {"end_index", static_cast<int>(i) - 1},
                            {"start_t", round6(t.at(start).get<double>())},
                            {"end_t", round6(t.at(i - 1).get<double>())},
                        });
                        total_points += static_cast<int>(i) - start;
                    }
                    start = -1;
                }
            }
            if (start >= 0 && static_cast<int>(n) - start >= MIN_CONSECUTIVE) {
                intervals.push_back({
                    {"start_index", start},
                    {"end_index", static_cast<int>(n) - 1},
                    {"start_t", round6(t.at(start).get<double>())},
                    {"end_t", round6(t.at(n - 1).get<double>())},
                });
                total_points += static_cast<int>(n) - start;
            }
            std::sort(intervals.begin(), intervals.end(),
                      [](const nlohmann::json &a, const nlohmann::json &b) {
                          return a.at("start_index").get<int>() < b.at("start_index").get<int>();
                      });
            if (!intervals.empty()) {
                ++runs_with;
            }
            const double peak = round6(max_abs_z);
            if (peak > worst_max_abs_z ||
                (peak == worst_max_abs_z &&
                 (worst_run_id.empty() || rid < worst_run_id))) {
                worst_max_abs_z = peak;
                worst_run_id = rid;
            }
            run_rows.push_back({
                {"run_id", rid},
                {"residual_mean", round6(mean)},
                {"residual_std", round6(std)},
                {"max_abs_z", round6(max_abs_z)},
                {"anomaly_intervals", intervals},
                {"anomaly_count", intervals.size()},
            });
            ++total_runs;
        }

        std::sort(run_rows.begin(), run_rows.end(), [](const nlohmann::json &a, const nlohmann::json &b) {
            return a.at("run_id").get<std::string>() < b.at("run_id").get<std::string>();
        });
        nlohmann::json runs = nlohmann::json::array();
        for (const auto &row : run_rows) {
            runs.push_back(row);
        }

        nlohmann::json report = {
            {"generated_at_utc", utc_now_iso()},
            {"runs", runs},
            {"summary",
             {{"total_runs", total_runs},
              {"runs_with_anomalies", runs_with},
              {"total_anomaly_points", total_points},
              {"worst_run_id", worst_run_id}}},
        };
        fs::create_directories(fs::path(out_path).parent_path());
        std::ofstream ofs(out_path);
        ofs << report.dump(2) << "\n";
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "report failed: " << ex.what() << "\n";
        return 1;
    }
}

}  // namespace kalman_analyzer
