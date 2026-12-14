#pragma once

#include <memory>
#include <string>

#include "srf_viz/qt/viz_plugin.hpp"

class QDockWidget;
class QLabel;
class QTimer;
class QWidget;

namespace lds03_srf::viz {

// LDS-03 dock for the Qt viewer: the lidar's diagnostics status (Lds03Node) — level, message, scans,
// bad packets, scan age — and a small polar plot of the latest scan (the viewer's "scan" topic).
// Reads only topics, so it works from a remote viewer. status_name is the node's diagnostics_name ("LDS-03").
class Lds03QtPlugin final : public srf_viz::qt::VizPlugin {
 public:
  explicit Lds03QtPlugin(std::string status_name = "LDS-03");
  void initialize(srf_viz::qt::VizHost& host) override;
  void shutdown() override;

 private:
  struct State;
  void refresh();

  std::string status_name_;
  std::shared_ptr<State> state_;
  srf_viz::qt::VizHost* host_ = nullptr;
  QDockWidget* dock_ = nullptr;
  QTimer* timer_ = nullptr;
  QLabel* status_ = nullptr;
  QLabel* scans_ = nullptr;
  QLabel* bad_ = nullptr;
  QLabel* age_ = nullptr;
  QLabel* port_ = nullptr;
  QWidget* plot_ = nullptr;
};

// Adds the plugin as "lds03" (select it with --plugins …,lds03).
void register_qt_plugin(srf_viz::qt::VizPluginRegistry& registry, std::string status_name = "LDS-03");

}  // namespace lds03_srf::viz
