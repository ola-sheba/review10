#include "kalman_analyzer/smooth.hpp"
#include "kalman_analyzer/kalman.hpp"
#include "kalman_analyzer/util.hpp"

#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <vector>

namespace fs = std::filesystem;

namespace kalman_analyzer {
namespace {

using Mat2 = std::array<std::array<double, 2>, 2>;
using Vec2 = std::array<double, 2>;

struct Step {
    double t{};
    double y{};
    double position{};
    double velocity{};
    double position_std{};
    double velocity_std{};
};

Mat2 mat_mul(const Mat2 &a, const Mat2 &b) {
    return {{{a[0][0] * b[0][0] + a[0][1] * b[1][0], a[0][0] * b[0][1] + a[0][1] * b[1][1]},
             {a[1][0] * b[0][0] + a[1][1] * b[1][0], a[1][0] * b[0][1] + a[1][1] * b[1][1]}}};
}

Vec2 mat_vec(const Mat2 &a, const Vec2 &v) {
    return {a[0][0] * v[0] + a[0][1] * v[1], a[1][0] * v[0] + a[1][1] * v[1]};
}

Mat2 mat_add(const Mat2 &a, const Mat2 &b) {
    return {{{a[0][0] + b[0][0], a[0][1] + b[0][1]}, {a[1][0] + b[1][0], a[1][1] + b[1][1]}}};
}

Mat2 mat_transpose(const Mat2 &a) {
    return {{{a[0][0], a[1][0]}, {a[0][1], a[1][1]}}};
}

Mat2 mat_inv(const Mat2 &a) {
    const double det = a[0][0] * a[1][1] - a[0][1] * a[1][0];
    return {{{a[1][1] / det, -a[0][1] / det}, {-a[1][0] / det, a[0][0] / det}}};
}

std::vector<Step> rts_smooth(const Meta &meta, const std::vector<double> &t,
                             const std::vector<double> &y) {
    const size_t n = t.size();
    if (n == 0 || t.size() != y.size()) {
        return {};
    }
    const double dt = meta.dt;
    const double q = meta.q_process;
    const double r = meta.r_measurement;
    const Mat2 f = {{{1.0, dt}, {0.0, 1.0}}};
    const Vec2 h = {1.0, 0.0};
    const Mat2 qm = {{{q * dt * dt * dt * dt / 4.0, q * dt * dt * dt / 2.0},
                      {q * dt * dt * dt / 2.0, q * dt * dt}}};

    Vec2 x = {meta.x0_position, meta.x0_velocity};
    Mat2 p = {{{meta.p0_position_variance, 0.0}, {0.0, meta.p0_velocity_variance}}};
    std::vector<Vec2> xs_f(n);
    std::vector<Mat2> ps_f(n);

    for (size_t k = 0; k < n; ++k) {
        x = mat_vec(f, x);
        p = mat_add(mat_mul(mat_mul(f, p), mat_transpose(f)), qm);
        const double innov = y[k] - (h[0] * x[0] + h[1] * x[1]);
        const double s =
            h[0] * (p[0][0] * h[0] + p[0][1] * h[1]) + h[1] * (p[1][0] * h[0] + p[1][1] * h[1]) + r;
        const double k0 = (p[0][0] * h[0] + p[0][1] * h[1]) / s;
        const double k1 = (p[1][0] * h[0] + p[1][1] * h[1]) / s;
        x[0] += k0 * innov;
        x[1] += k1 * innov;
        p[0][0] -= k0 * (h[0] * p[0][0] + h[1] * p[1][0]);
        p[0][1] -= k0 * (h[0] * p[0][1] + h[1] * p[1][1]);
        p[1][0] -= k1 * (h[0] * p[0][0] + h[1] * p[1][0]);
        p[1][1] -= k1 * (h[0] * p[0][1] + h[1] * p[1][1]);
        xs_f[k] = x;
        ps_f[k] = p;
    }

    std::vector<Step> out(n);
    x = xs_f[n - 1];
    p = ps_f[n - 1];
    for (int k = static_cast<int>(n) - 1; k >= 0; --k) {
        out[static_cast<size_t>(k)] = {
            t[static_cast<size_t>(k)], y[static_cast<size_t>(k)], x[0], x[1],
            std::sqrt(std::max(p[0][0], 0.0)), std::sqrt(std::max(p[1][1], 0.0))};
        if (k == 0) {
            break;
        }
        const size_t km = static_cast<size_t>(k - 1);
        const Vec2 xp = mat_vec(f, xs_f[km]);
        Mat2 pp = mat_add(mat_mul(mat_mul(f, ps_f[km]), mat_transpose(f)), qm);
        const Mat2 ft = mat_transpose(f);
        const Mat2 c = mat_mul(p, ft);
        const Mat2 g = mat_mul(c, mat_inv(pp));
        const Vec2 dx = {x[0] - xp[0], x[1] - xp[1]};
        x[0] = xs_f[km][0] + g[0][0] * dx[0] + g[0][1] * dx[1];
        x[1] = xs_f[km][1] + g[1][0] * dx[0] + g[1][1] * dx[1];
        p[0][0] = ps_f[km][0][0] + g[0][0] * (p[0][0] - pp[0][0]) + g[0][1] * (p[1][0] - pp[1][0]);
        p[0][1] = ps_f[km][0][1] + g[0][0] * (p[0][1] - pp[0][1]) + g[0][1] * (p[1][1] - pp[1][1]);
        p[1][0] = ps_f[km][1][0] + g[1][0] * (p[0][0] - pp[0][0]) + g[1][1] * (p[1][0] - pp[1][0]);
        p[1][1] = ps_f[km][1][1] + g[1][0] * (p[0][1] - pp[0][1]) + g[1][1] * (p[1][1] - pp[1][1]);
    }
    return out;
}

}  // namespace

int run_smooth(const std::string &cache_dir, const std::string &out_dir) {
    try {
        fs::create_directories(out_dir);
        for (const auto &entry : fs::directory_iterator(cache_dir)) {
            const std::string name = entry.path().filename().string();
            if (!entry.is_regular_file() || name == "manifest.json" ||
                name.rfind("run_", 0) != 0 || entry.path().extension() != ".json") {
                continue;
            }
            const auto cache = nlohmann::json::parse(std::ifstream(entry.path()));
            const Meta meta = meta_from_json(cache.at("meta"));
            const auto &series = cache.at("series");
            std::vector<double> t = series.at("t").get<std::vector<double>>();
            std::vector<double> y = series.at("y").get<std::vector<double>>();
            const auto steps = rts_smooth(meta, t, y);
            nlohmann::json timesteps = nlohmann::json::array();
            for (const auto &step : steps) {
                timesteps.push_back({
                    {"t", round6(step.t)},
                    {"y", round6(step.y)},
                    {"position", round6(step.position)},
                    {"velocity", round6(step.velocity)},
                    {"position_std", round6(step.position_std)},
                    {"velocity_std", round6(step.velocity_std)},
                });
            }
            nlohmann::json out = {
                {"run_id", meta.run_id},
                {"sample_rate_hz", round6(meta.sample_rate_hz)},
                {"timesteps", timesteps},
            };
            const fs::path path = fs::path(out_dir) / (meta.run_id + ".json");
            std::ofstream ofs(path);
            ofs << out.dump(2) << "\n";
        }
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "smooth failed: " << ex.what() << "\n";
        return 1;
    }
}

}  // namespace kalman_analyzer
