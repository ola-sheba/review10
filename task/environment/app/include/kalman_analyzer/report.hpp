#pragma once

#include <string>

namespace kalman_analyzer {

int run_report(const std::string &cache_dir, const std::string &smooth_dir,
               const std::string &out_path);

}  // namespace kalman_analyzer
