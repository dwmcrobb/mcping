#include <array>
#include <iostream>
#include <map>
#include <vector>

#include <QApplication>
#include <QTimer>
#include <QtWidgets/QMainWindow>
#include <qcustomplot.h>

#include "DwmMcpingHostPingers.hh"
#include "DwmMcpingTargetPlotElements.hh"

using namespace std;

static QCustomPlot                      *g_customPlot = nullptr;
static Dwm::Mcping::HostPingers         *g_hostPingers = nullptr;

using Targets = vector<pair<string,Dwm::Mcping::TargetPlotElements *>>;

static Targets  g_targets;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void SetCustomPlotBackground(QCustomPlot *customPlot)
{
  QLinearGradient  gradient(QPointF(100, 0), QPointF(192, 0));
  gradient.setColorAt(0, Qt::black);
  gradient.setColorAt(0.5, QColor(0, 180, 30, 125));
  gradient.setColorAt(1, Qt::black);
  // QBrush  brush(gradient);
  QBrush  brush(Qt::black);
  customPlot->setBackground(brush);
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void UpdateTarget(Targets::iterator it)
{
  array<uint32_t,5>       stats;
  Dwm::Mcping::RttDatum   lastDatum;
  double                  pktLoss;
  
  if (g_hostPingers->GetRttStats(it->first, stats, lastDatum, pktLoss)) {
    it->second->Update(stats, lastDatum, pktLoss);
  }
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void UpdateOneTarget()
{
  static auto  it = g_targets.begin();
  static auto  previt = g_targets.end() - 1;

  UpdateTarget(it);
  previt->second->SetStatBoxBrushInactive();
  ++it;
  if (it == g_targets.end()) {
    it = g_targets.begin();
  }
  ++previt;
  if (previt == g_targets.end()) {
    previt = g_targets.begin();
  }
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
int main(int argc, char *argv[])
{
  QApplication  app(argc, argv);

  vector<string>  hosts;
  for (int arg = 1; arg < argc; ++arg) {
    hosts.push_back(argv[arg]);
  }
  Dwm::Mcping::HostPingers  hostPingers(hosts);
  g_hostPingers = &hostPingers;
  
  QMainWindow  *mainWindow = new QMainWindow();
  mainWindow->setCursor(QCursor(Qt::BlankCursor));
  mainWindow->resize(1920, 1200);

  QCustomPlot  *customPlot = new QCustomPlot(mainWindow);
  customPlot->setOpenGl(true);
  
  g_customPlot = customPlot;
  customPlot->resize(1920, 1200);
  SetCustomPlotBackground(customPlot);
  QSharedPointer<QCPAxisTickerText> xTicker(new QCPAxisTickerText);

  int  hostIndex = 1;
  for (const auto & host : hosts) {
    Dwm::Mcping::TargetPlotElements *target =
      new Dwm::Mcping::TargetPlotElements(customPlot, xTicker, hostIndex,
                                          host.c_str());
    g_targets.push_back(make_pair(host, target));
    ++hostIndex;
  }

  // prepare manual x axis labels:
  customPlot->xAxis->setSubTicks(false);
  customPlot->xAxis->setTickLength(0, 4);
  customPlot->xAxis->setTickLabelRotation(-90);
#if 1
  QFont xAxisLabelFont = customPlot->xAxis->tickLabelFont();
  xAxisLabelFont.setPointSize(18);
  customPlot->xAxis->setTickLabelFont(xAxisLabelFont);
#endif
  customPlot->xAxis->setTicker(xTicker);
  
  QPen  plotAxisPen(QColor(0, 255, 0, 128));
  customPlot->xAxis->setBasePen(plotAxisPen);
  customPlot->xAxis->setTickPen(plotAxisPen);
  customPlot->xAxis->setTickLabelColor(QColor(255, 255, 255, 255));
  QPen  plotXGridPen(QColor(0, 30, 0, 128));
  customPlot->xAxis->grid()->setPen(plotXGridPen);
  
  // prepare axes:
  QPen  plotGridPen(QColor(0, 100, 0, 128));
  customPlot->yAxis->setLabel(QString::fromUtf8("RTT (msecs)"));
  customPlot->yAxis->setLabelColor(Qt::white);
  customPlot->rescaleAxes();
  customPlot->yAxis->setScaleType(QCPAxis::stLogarithmic);
  customPlot->yAxis->setTicker(QSharedPointer<QCPAxisTickerLog>(new QCPAxisTickerLog));
  customPlot->yAxis->setRange(0.01, 100);
  customPlot->yAxis->setBasePen(plotAxisPen);
  customPlot->yAxis->setTickPen(plotAxisPen);
  customPlot->yAxis->setSubTicks(true);
  customPlot->yAxis->setSubTickPen(plotAxisPen);
  customPlot->yAxis->grid()->setPen(plotGridPen);
  customPlot->yAxis->setTickLabelColor(QColor(255, 255, 255, 255));

  //  packet loss graph
  customPlot->addGraph(customPlot->xAxis, customPlot->yAxis2);
  customPlot->graph(0)->setPen(QPen(Qt::green));
  customPlot->yAxis2->setScaleType(QCPAxis::stLogarithmic);
  customPlot->yAxis2->setTicker(QSharedPointer<QCPAxisTickerLog>(new QCPAxisTickerLog));
  customPlot->yAxis2->setRange(0.1, 100);
  customPlot->yAxis2->setLabel(QString::fromUtf8("packet loss (percent)"));
  customPlot->yAxis2->setLabelColor(Qt::white);
  customPlot->yAxis2->setBasePen(QPen(QColor(Qt::green)));
  customPlot->yAxis2->setTickPen(QPen(QColor(Qt::green)));
  customPlot->yAxis2->setSubTicks(true);
  customPlot->yAxis2->setSubTickPen(QPen(QColor(Qt::green)));
  customPlot->yAxis2->setTickLabelColor(QColor(255, 255, 255, 255));
  customPlot->yAxis2->setVisible(true);
  customPlot->xAxis->scaleRange(1.1, customPlot->xAxis->range().center());
         
  // customPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

  hostPingers.Start();
  
  mainWindow->show();

  for (auto target : g_targets) {
    target.second->SetStatBoxBrushInactive();
  }
  QTimer  dataTimer;
  dataTimer.setInterval(750);
  QObject::connect(&dataTimer, &QTimer::timeout,
                   [] () { UpdateOneTarget(); });
  dataTimer.start();
  
  return app.exec();
}
