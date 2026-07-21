#include "kalman_analyzer/kalman.hpp"

namespace kalman_analyzer {

Meta meta_from_json(const nlohmann::json &meta) {
    Meta m;
    m.run_id = meta.at("run_id").get<std::string>();
    m.sample_rate_hz = meta.at("sample_rate_hz").get<double>();
    m.dt = meta.at("dt").get<double>();
    m.q_process = meta.at("q_process").get<double>();
    m.r_measurement = meta.at("r_measurement").get<double>();
    m.x0_position = meta.at("x0_position").get<double>();
    m.x0_velocity = meta.at("x0_velocity").get<double>();
    m.p0_position_variance = meta.at("p0_position_variance").get<double>();
    m.p0_velocity_variance = meta.at("p0_velocity_variance").get<double>();
    m.n_timesteps = meta.at("n_timesteps").get<int>();
    return m;
}

}  // namespace kalman_analyzer
