#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace kalman_analyzer {

struct Meta {
    std::string run_id;
    double sample_rate_hz{};
    double dt{};
    double q_process{};
    double r_measurement{};
    double x0_position{};
    double x0_velocity{};
    double p0_position_variance{};
    double p0_velocity_variance{};
    int n_timesteps{};
};

Meta meta_from_json(const nlohmann::json &meta);

}  // namespace kalman_analyzer
