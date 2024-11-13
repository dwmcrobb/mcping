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

// static std::vector<Dwm::Mcping::TargetPlotElements *>  g_statBoxes;
static QCustomPlot                      *g_customPlot = nullptr;
static Dwm::Mcping::HostPingers         *g_hostPingers = nullptr;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void SetCustomPlotBackground(QCustomPlot *customPlot)
{
  QLinearGradient  gradient(QPointF(0, 0), QPointF(1920, 1200));
  gradient.setColorAt(0, QColor(0, 80, 30, 255));
  gradient.setColorAt(1, Qt::black);
  // QBrush  brush(gradient);
  QBrush  brush(Qt::black);
  customPlot->setBackground(brush);
  return;
}

std::map<std::string,Dwm::Mcping::TargetPlotElements *>  g_boxes;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void UpdateStatBox(std::map<std::string,Dwm::Mcping::TargetPlotElements *>::iterator it)
{
  std::array<uint32_t,5>  stats;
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
void TestDataSlot()
{
  static std::map<std::string,Dwm::Mcping::TargetPlotElements *>::iterator
    it = g_boxes.begin();
  static std::map<std::string,Dwm::Mcping::TargetPlotElements *>::iterator
    previt = it;

  ++it;
  if (it == g_boxes.end()) {
    it = g_boxes.begin();
  }
  UpdateStatBox(it);
  previt->second->SetStatBoxBrushInactive();
  // previt->second->layer()->replot();
  ++previt;
  if (previt == g_boxes.end()) {
    previt = g_boxes.begin();
  }
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
int main(int argc, char *argv[])
{
  QApplication  app(argc, argv);

  std::vector<std::string>  hosts;
  for (int arg = 1; arg < argc; ++arg) {
    hosts.push_back(argv[arg]);
  }
  Dwm::Mcping::HostPingers  hostPingers(hosts);
  g_hostPingers = &hostPingers;
  
  QMainWindow  *mainWindow = new QMainWindow();
  mainWindow->setCursor(QCursor(Qt::BlankCursor));
  mainWindow->resize(1920, 1200);
  // mainWindow->resize(1024, 768);

  QCustomPlot  *customPlot = new QCustomPlot(mainWindow);
  // customPlot->setOpenGl(true);
  
  g_customPlot = customPlot;
  customPlot->resize(1920, 1200);
  // customPlot->resize(1024, 768);
  SetCustomPlotBackground(customPlot);
  QSharedPointer<QCPAxisTickerText> xTicker(new QCPAxisTickerText);

  int  hostIndex = 1;
  for (const auto & host : hosts) {
    g_boxes[host] =
      new Dwm::Mcping::TargetPlotElements(customPlot, xTicker, hostIndex,
                                          host.c_str());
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
  customPlot->graph(0)->setPen(QPen(Qt::red));
  customPlot->yAxis2->setScaleType(QCPAxis::stLogarithmic);
  customPlot->yAxis2->setTicker(QSharedPointer<QCPAxisTickerLog>(new QCPAxisTickerLog));
  customPlot->yAxis2->setRange(0.1, 100);
  customPlot->yAxis2->setLabel(QString::fromUtf8("packet loss (percent)"));
  customPlot->yAxis2->setLabelColor(Qt::white);
  customPlot->yAxis2->setBasePen(QPen(QColor(Qt::red)));
  customPlot->yAxis2->setTickPen(QPen(QColor(Qt::red)));
  customPlot->yAxis2->setSubTicks(true);
  customPlot->yAxis2->setSubTickPen(QPen(QColor(Qt::red)));
  customPlot->yAxis2->setTickLabelColor(QColor(255, 255, 255, 255));
  customPlot->yAxis2->setVisible(true);
  customPlot->xAxis->scaleRange(1.1, customPlot->xAxis->range().center());
         
  // customPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

  hostPingers.Start();
  
  mainWindow->show();

  for (auto target : g_boxes) {
    target.second->SetStatBoxBrushInactive();
  }
  QTimer  dataTimer;
  dataTimer.setInterval(1000);
  QObject::connect(&dataTimer, &QTimer::timeout,
                   [] () { TestDataSlot(); });
  dataTimer.start();
  
  return app.exec();
}
