#include "lds03_srf_tui_plugin.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <optional>

#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"

namespace lds03_srf::viz {

namespace {

using Clock = std::chrono::steady_clock;

// Written by the subscription callback (engine thread), read by the screen.
struct State {
  std::mutex mutex;
  std::optional<srf_engine::msgs::DiagnosticStatus> status;
  Clock::time_point at{};
};

ftxui::Color level_color(int level) {
  return level <= 0 ? ftxui::Color(ftxui::Color::Green) : level == 1 ? ftxui::Color(ftxui::Color::Yellow) : ftxui::Color(ftxui::Color::Red);
}

class Lds03Tab final : public ftxui::ComponentBase {
 public:
  Lds03Tab(srf_viz::tui::TuiHost& host, std::string status_name) : name_(std::move(status_name)) {
    host.node().subscribe<srf_engine::msgs::DiagnosticArray>(
        "diagnostics",
        [state = state_, name = name_](const srf_engine::msgs::DiagnosticArray& array) {
          for (const auto& status : array.status) {
            if (status.name != name) continue;
            std::lock_guard<std::mutex> lock(state->mutex);
            state->status = status;
            state->at = Clock::now();
          }
        },
        srf_engine::QOS_DEFAULT);
  }

  ftxui::Element OnRender() override {
    using namespace ftxui;
    std::optional<srf_engine::msgs::DiagnosticStatus> status;
    {
      std::lock_guard<std::mutex> lock(state_->mutex);
      if (Clock::now() - state_->at <= std::chrono::seconds(3)) status = state_->status;
    }
    if (!status) return text(" " + name_ + ": no data (nothing on diagnostics for 3 s)") | dim;
    std::map<std::string, std::string> values;
    for (const auto& entry : status->values) values[entry.key] = entry.value;
    const auto get = [&](const std::string& key) {
      const auto found = values.find(key);
      return found == values.end() ? std::string("-") : found->second;
    };
    const auto row = [](const std::string& label, Element value) { return hbox({text(" " + label) | size(WIDTH, EQUAL, 13), std::move(value)}); };
    const std::string bad = get("bad_packets");
    return vbox({
        hbox({text(" " + status->name + " ") | bold, text(status->message.empty() ? "-" : status->message) | color(level_color(status->level))}),
        separator(),
        row("scans", text(get("scans")) | bold),
        row("bad packets", text(bad) | bold | color(bad == "0" || bad == "-" ? Color(Color::Green) : Color(Color::Yellow))),
        row("scan age", text(get("scan_age") + " s") | bold),
        row("port", text(get("port") + " · connected " + get("connected")) | dim),
    });
  }

 private:
  std::string name_;
  std::shared_ptr<State> state_ = std::make_shared<State>();
};

class Lds03TuiPlugin final : public srf_viz::tui::TuiPlugin {
 public:
  explicit Lds03TuiPlugin(std::string status_name) : TuiPlugin({"lds03", "LDS-03"}), status_name_(std::move(status_name)) {}
  void initialize(srf_viz::tui::TuiHost& host) override { host.add_tab("LDS-03", std::make_shared<Lds03Tab>(host, status_name_)); }

 private:
  std::string status_name_;
};

}  // namespace

void register_tui_plugin(srf_viz::tui::TuiPluginRegistry& registry, std::string status_name) {
  registry.add("lds03", [status_name] { return std::make_unique<Lds03TuiPlugin>(status_name); });
}

}  // namespace lds03_srf::viz
