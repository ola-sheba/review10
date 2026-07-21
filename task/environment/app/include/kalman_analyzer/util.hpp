#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace kalman_analyzer {

double round6(double v);
nlohmann::json round_json6(const nlohmann::json &value);
std::string utc_now_iso();

}  // namespace kalman_analyzer
