#include "kalman_analyzer/util.hpp"

#include <chrono>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace kalman_analyzer {

double round6(double v) {
    return std::round(v * 1e6) / 1e6;
}

nlohmann::json round_json6(const nlohmann::json &value) {
    if (value.is_number_float() || value.is_number_integer()) {
        return round6(value.get<double>());
    }
    if (value.is_array()) {
        nlohmann::json arr = nlohmann::json::array();
        for (const auto &item : value) {
            arr.push_back(round_json6(item));
        }
        return arr;
    }
    if (value.is_object()) {
        nlohmann::json obj = nlohmann::json::object();
        for (auto it = value.begin(); it != value.end(); ++it) {
            obj[it.key()] = round_json6(it.value());
        }
        return obj;
    }
    return value;
}

std::string utc_now_iso() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    gmtime_r(&t, &tm);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

}  // namespace kalman_analyzer
