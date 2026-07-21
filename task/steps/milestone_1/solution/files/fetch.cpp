#include "kalman_analyzer/fetch.hpp"
#include "kalman_analyzer/http.hpp"
#include "kalman_analyzer/util.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

namespace kalman_analyzer {

int run_fetch(const std::string &base_url, const std::string &out_dir) {
    try {
        fs::create_directories(out_dir);
        const std::string manifest_body = http_get(base_url + "/api/v1/experiments");
        const auto manifest = nlohmann::json::parse(manifest_body);
        const std::string stamp = utc_now_iso();
        std::vector<std::string> run_ids;
        for (const auto &run : manifest.at("runs")) {
            const std::string rid = run.at("run_id").get<std::string>();
            run_ids.push_back(rid);
            const auto meta = nlohmann::json::parse(
                http_get(base_url + "/api/v1/experiments/" + rid + "/meta"));
            const auto series = nlohmann::json::parse(
                http_get(base_url + "/api/v1/experiments/" + rid + "/series"));
            nlohmann::json payload = {
                {"run_id", rid},
                {"meta", meta},
                {"series", series},
                {"fetched_at_utc", stamp},
            };
            const fs::path out = fs::path(out_dir) / (rid + ".json");
            std::ofstream ofs(out);
            ofs << payload.dump(2) << "\n";
        }
        std::sort(run_ids.begin(), run_ids.end());
        nlohmann::json index = {
            {"fetched_at_utc", stamp},
            {"api_version", manifest.at("api_version")},
            {"seed", manifest.at("seed")},
            {"run_count", static_cast<int>(run_ids.size())},
            {"run_ids", run_ids},
        };
        std::ofstream manifest_ofs(fs::path(out_dir) / "manifest.json");
        manifest_ofs << index.dump(2) << "\n";
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "fetch failed: " << ex.what() << "\n";
        return 1;
    }
}

}  // namespace kalman_analyzer
