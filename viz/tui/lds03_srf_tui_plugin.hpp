#pragma once

#include <string>

#include "srf/viz_tui/tui_plugin.hpp"

namespace lds03_srf::viz {

// Adds the "lds03" terminal-viewer tab: the lidar's diagnostics status (level, message, scans, bad packets,
// scan age). Reads only the diagnostics topic. status_name is the node's diagnostics_name ("LDS-03").
void register_tui_plugin(srf::viz_tui::TuiPluginRegistry& registry, std::string status_name = "LDS-03");

}  // namespace lds03_srf::viz
