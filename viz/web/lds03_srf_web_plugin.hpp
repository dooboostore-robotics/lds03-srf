#pragma once

#include <string>

#include "srf_viz/web/viz_web_plugins.hpp"

namespace lds03_srf::viz {

// LDS-03 panel for the web viewer: the browser module /lds03_srf.js (made from viz/web/front/index.ts; this repo's artifacts/viz/web, which
// configure() adds to the gateway's static folders) shows the lidar's diagnostics status — level, message, scans,
// bad packets, scan age — and a polar plot of the latest scan. configure() also forwards "scan" (diagnostics is
// forwarded by the gateway by default).
// A status_name other than the default reaches the module as ?status=<name>.
class Lds03WebPlugin final : public srf_viz::web::VizWebPlugin {
 public:
  explicit Lds03WebPlugin(const std::string& status_name = "LDS-03");
  void configure(srf_viz::web::VizWebHost& host) override;
};

// Adds the plugin as "lds03".
void register_web_plugin(srf_viz::web::VizWebPluginRegistry& registry, std::string status_name = "LDS-03");

}  // namespace lds03_srf::viz
