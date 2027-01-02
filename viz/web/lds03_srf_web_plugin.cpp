#include "lds03_srf_web_plugin.hpp"

#include <cctype>
#include <cstdio>
#include <memory>

namespace lds03_srf::viz {

namespace {

std::string module_path(const std::string& status_name) {
  std::string module = "/lds03_srf.js";
  if (status_name == "LDS-03") return module;
  module += "?status=";
  for (const unsigned char c : status_name) {
    char escaped[4];
    std::snprintf(escaped, sizeof(escaped), "%%%02X", c);
    module += std::isalnum(c) != 0 ? std::string(1, static_cast<char>(c)) : std::string(escaped);
  }
  return module;
}

}  // namespace

Lds03WebPlugin::Lds03WebPlugin(const std::string& status_name)
    : VizWebPlugin({"lds03", "LDS-03", module_path(status_name)}) {}

void Lds03WebPlugin::configure(srf_viz::web::VizWebHost& host) {
  host.add_www(LDS03_SRF_VIZ_WEB_WWW);
  host.add_lang(LDS03_SRF_LANG);
  host.add_topic({"scan", srf_engine::net::Kind::Scan, srf_engine::QOS_SENSOR_DATA});  // the polar plot
  host.add_topic({"scan_raw", srf_engine::net::Kind::Scan, srf_engine::QOS_SENSOR_DATA});  // with the robot itself in it, yellow
}

void register_web_plugin(srf_viz::web::VizWebPluginRegistry& registry, std::string status_name) {
  registry.add("lds03", [status_name] { return std::make_unique<Lds03WebPlugin>(status_name); });
}

}  // namespace lds03_srf::viz
