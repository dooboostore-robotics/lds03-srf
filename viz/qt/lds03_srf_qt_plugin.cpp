#include "lds03_srf_qt_plugin.hpp"

#include <QDockWidget>
#include <QGridLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <mutex>
#include <optional>

#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/qt/viz_model.hpp"

namespace lds03_srf::viz {

namespace {

using Clock = std::chrono::steady_clock;
constexpr auto kNoData = std::chrono::seconds(3);

QString value(const std::map<std::string, std::string>& values, const std::string& key) {
  const auto found = values.find(key);
  return found == values.end() ? QString("-") : QString::fromStdString(found->second);
}

const char* level_color(int level) { return level <= 0 ? "#54d18c" : level == 1 ? "#ffb36b" : "#ff6b6b"; }

// Latest scan seen from above: robot forward is up, rings every metre.
class PolarPlot final : public QWidget {
 public:
  explicit PolarPlot(QWidget* parent) : QWidget(parent) { setMinimumSize(160, 160); }
  void set_scan(std::shared_ptr<const srf_engine::msgs::LaserScan> scan) {
    if (scan == scan_) return;
    scan_ = std::move(scan);
    update();
  }

 protected:
  void paintEvent(QPaintEvent*) override {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#11161d"));
    const double radius = std::min(width(), height()) / 2.0 - 4.0;
    const QPointF center(width() / 2.0, height() / 2.0);
    const double range = scan_ && scan_->range_max > 0 ? std::min(scan_->range_max, 4.0) : 4.0;
    const double scale = radius / range;
    painter.setPen(QColor("#2a3340"));
    for (int metre = 1; metre <= static_cast<int>(range); ++metre) painter.drawEllipse(center, metre * scale, metre * scale);
    painter.drawLine(QPointF(center.x(), center.y() - radius), center);
    painter.setPen(QColor("#ff5555"));
    if (!scan_) return;
    for (std::size_t i = 0; i < scan_->ranges.size(); ++i) {
      const double r = scan_->ranges[i];
      if (!std::isfinite(r) || r < scan_->range_min || r > range) continue;
      const double angle = scan_->angle_min + static_cast<double>(i) * scan_->angle_increment;
      painter.drawPoint(QPointF(center.x() - r * std::sin(angle) * scale, center.y() - r * std::cos(angle) * scale));
    }
  }

 private:
  std::shared_ptr<const srf_engine::msgs::LaserScan> scan_;
};

}  // namespace

// Written by the subscription callback (engine thread), read by the Qt timer.
struct Lds03QtPlugin::State {
  std::mutex mutex;
  std::optional<srf_engine::msgs::DiagnosticStatus> status;
  Clock::time_point at{};
};

Lds03QtPlugin::Lds03QtPlugin(std::string status_name)
    : VizPlugin({"lds03", "LDS-03", "1.0", {"diagnostics", "scan"}}),
      status_name_(std::move(status_name)),
      state_(std::make_shared<State>()) {}

void Lds03QtPlugin::initialize(srf_viz::qt::VizHost& host) {
  host.add_lang(LDS03_SRF_LANG);
  host_ = &host;
  host.add_display_tool("scan");
  host.model().node().subscribe<srf_engine::msgs::DiagnosticArray>(
      "diagnostics",
      [state = state_, name = status_name_, model = &host.model()](const srf_engine::msgs::DiagnosticArray& array) {
        if (!model->from_focus()) return;  // 로봇 여럿: 창 아래 "보는 로봇" 의 보드 · 장치만
        for (const auto& status : array.status) {
          if (status.name != name) continue;
          std::lock_guard<std::mutex> lock(state->mutex);
          state->status = status;
          state->at = Clock::now();
        }
      },
      srf_engine::QOS_DEFAULT);

  dock_ = new QDockWidget("LDS-03", &host.window());
  dock_->setObjectName("lds03Dock");
  dock_->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
  dock_->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetClosable);
  auto* panel = new QWidget(dock_);
  auto* grid = new QGridLayout(panel);
  grid->setContentsMargins(8, 8, 8, 8);
  grid->setHorizontalSpacing(8);
  grid->setVerticalSpacing(3);
  const auto add_row = [&](const char* label, QLabel*& target) {
    const int row = grid->rowCount();
    grid->addWidget(new QLabel(label, panel), row, 0);
    target = new QLabel("-", panel);
    target->setTextInteractionFlags(Qt::TextSelectableByMouse);
    grid->addWidget(target, row, 1);
  };
  add_row(srf_viz::i18n::tr_later("lds03-srf.lds03.status"), status_);
  add_row(srf_viz::i18n::tr_later("lds03-srf.common.scans"), scans_);
  add_row(srf_viz::i18n::tr_later("lds03-srf.common.bad_packets"), bad_);
  add_row(srf_viz::i18n::tr_later("lds03-srf.common.scan_age"), age_);
  add_row(srf_viz::i18n::tr_later("lds03-srf.common.port"), port_);
  plot_ = new PolarPlot(panel);
  grid->addWidget(plot_, grid->rowCount(), 0, 1, 2);
  grid->setColumnStretch(1, 1);
  dock_->setWidget(panel);
  host.add_dock(dock_, Qt::RightDockWidgetArea);

  timer_ = new QTimer(dock_);
  QObject::connect(timer_, &QTimer::timeout, dock_, [this] { refresh(); });
  timer_->start(200);
  refresh();
}

void Lds03QtPlugin::shutdown() {
  if (timer_ != nullptr) timer_->stop();
}

void Lds03QtPlugin::refresh() {
  static_cast<PolarPlot*>(plot_)->set_scan(host_->model().scan());
  std::optional<srf_engine::msgs::DiagnosticStatus> status;
  bool stale = true;
  {
    std::lock_guard<std::mutex> lock(state_->mutex);
    status = state_->status;
    stale = !status || Clock::now() - state_->at > kNoData;
  }
  if (stale) {
    status_->setText("<span style='color:#8e9bb0'>" + QObject::tr("lds03-srf.lds03.no_data").arg(QString::fromStdString(status_name_).toHtmlEscaped()) + "</span>");
    for (QLabel* label : {scans_, bad_, age_, port_}) label->setText("-");
    return;
  }
  std::map<std::string, std::string> values;
  for (const auto& entry : status->values) values[entry.key] = entry.value;
  status_->setText(QString("<span style='color:%1'>%2</span>")
                       .arg(level_color(status->level), QString::fromStdString(status->message.empty() ? "-" : status->message).toHtmlEscaped()));
  scans_->setText(QString("<b>%1</b>").arg(value(values, "scans")));
  const QString bad = value(values, "bad_packets");
  bad_->setText(QString("<span style='color:%1'><b>%2</b></span>").arg(bad == "0" || bad == "-" ? "#54d18c" : "#ffb36b", bad));
  const QString age = value(values, "scan_age");  // 2 초 넘게 늦으면 경고 색 (web 과 같다)
  age_->setText(age.toDouble() > 2 ? QString("<span style='color:#ffb36b'><b>%1 s</b></span>").arg(age) : QString("<b>%1 s</b>").arg(age));
  port_->setText(QObject::tr("lds03-srf.lds03.connected").arg(value(values, "port"), value(values, "connected")));
}

void register_qt_plugin(srf_viz::qt::VizPluginRegistry& registry, std::string status_name) {
  registry.add("lds03", [status_name] { return std::make_unique<Lds03QtPlugin>(status_name); });
}

}  // namespace lds03_srf::viz
