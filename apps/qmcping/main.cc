#include <array>
#include <iostream>
#include <map>
#include <vector>

#include <QApplication>
#include <QTimer>
#include <QtWidgets/QMainWindow>
#include <qcustomplot.h>

#include "DwmSysLogger.hh"
#include "DwmMcpingHostPingers.hh"
#include "DwmMcpingTargetPlotElements.hh"
#include "DwmMcpingLegendLogo.hh"

using namespace std;

static QCustomPlot                      *g_customPlot = nullptr;
static Dwm::Mcping::HostPingers         *g_hostPingers = nullptr;

using Targets = vector<pair<string,Dwm::Mcping::TargetPlotElements *>>;

static Targets  g_targets;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static void SetCustomPlotBackground(QCustomPlot *customPlot)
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
static void UpdateTarget(Targets::iterator it)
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
static void UpdateOneTarget()
{
  static auto  it = g_targets.begin();
  static auto  previt = g_targets.end() - 1;

  UpdateTarget(it);
  previt->second->SetBarInactive();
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
static void ConfigureXAxis(QCustomPlot *customPlot,
                           QSharedPointer<QCPAxisTickerText> xTicker)
{
  customPlot->xAxis->setSubTicks(false);
  customPlot->xAxis->setTickLength(0, 4);
  customPlot->xAxis->setTickLabelRotation(-90);

  QFont labelFont = customPlot->xAxis->tickLabelFont();
  labelFont.setPointSize(18);
  customPlot->xAxis->setTickLabelFont(labelFont);
  customPlot->xAxis->setTicker(xTicker);
  
  QPen  axisPen(QColor(0, 255, 0, 128));
  customPlot->xAxis->setBasePen(axisPen);
  customPlot->xAxis->setTickPen(axisPen);
  customPlot->xAxis->setTickLabelColor(QColor(Qt::white));

  QPen  gridPen(QColor(0, 60, 0, 128));
  customPlot->xAxis->grid()->setPen(gridPen);
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static void ConfigureYAxis(QCustomPlot *customPlot)
{
  QFont labelFont = customPlot->yAxis->labelFont();
  labelFont.setPointSize(18);
  customPlot->yAxis->setLabelFont(labelFont);
  
  customPlot->yAxis->setLabel(QString::fromUtf8("RTT (msecs)"));
  customPlot->yAxis->setLabelColor(QColor(Qt::white));
  customPlot->rescaleAxes();
  customPlot->yAxis->setScaleType(QCPAxis::stLogarithmic);
  customPlot->yAxis->setTicker(QSharedPointer<QCPAxisTickerLog>(new QCPAxisTickerLog));
  customPlot->yAxis->setRange(0.01, 100);

  customPlot->yAxis->setBasePen(QPen(QColor(255,255,255,255)));
  QPen  axisPen(QColor(0,255,0,128));
  customPlot->yAxis->setTickPen(axisPen);
  customPlot->yAxis->setSubTickPen(axisPen);
  customPlot->yAxis->setSubTicks(true);

  customPlot->yAxis->grid()->setPen(QPen(QColor(0,100,0,128)));
  customPlot->yAxis->grid()->setSubGridPen(QPen(QColor(0,100,0,64)));
  customPlot->yAxis->grid()->setSubGridVisible(true);
  customPlot->yAxis->setTickLabelColor(QColor(255,255,255,255));
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static void ConfigureYAxis2(QCustomPlot *customPlot)
{
  customPlot->yAxis2->setScaleType(QCPAxis::stLogarithmic);
  customPlot->yAxis2->setTicker(QSharedPointer<QCPAxisTickerLog>(new QCPAxisTickerLog));
  customPlot->yAxis2->setRange(0.5, 100);

  QFont labelFont = customPlot->yAxis->labelFont();
  labelFont.setPointSize(18);
  customPlot->yAxis2->setLabelFont(labelFont);
  customPlot->yAxis2->setLabel(QString::fromUtf8("% packet loss"));
  customPlot->yAxis2->setLabelColor(QColor(255,255,255,255));
  customPlot->yAxis2->setBasePen(QPen(QColor(255,255,255,255)));
  customPlot->yAxis2->setTickPen(QPen(QColor(255,0,0,100)));
  customPlot->yAxis2->setSubTicks(true);
  customPlot->yAxis2->setSubTickPen(QPen(QColor(255,0,0,127)));
  customPlot->yAxis2->setTickLabelColor(QColor(255, 255, 255, 255));
  customPlot->yAxis2->grid()->setPen(QPen(QColor(255,0,0,60)));
  customPlot->yAxis2->grid()->setVisible(true);
  customPlot->yAxis2->grid()->setSubGridVisible(false);
  customPlot->yAxis2->setVisible(true);
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static void ConfigureXAxis2(QCustomPlot *customPlot,
                            QSharedPointer<QCPAxisTickerText> xTicker)
{
  customPlot->xAxis2->setBasePen(QPen(QColor(Qt::green)));
  customPlot->xAxis2->setTickPen(QPen(QColor(Qt::green)));
  customPlot->xAxis2->setTickLength(0, 0);
  customPlot->xAxis2->setTicker(xTicker);
  customPlot->xAxis2->setSubTicks(false);
  customPlot->xAxis2->setVisible(true);
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
int main(int argc, char *argv[])
{
  QApplication::setSetuidAllowed(true);
  QApplication  app(argc, argv);
  Dwm::SysLogger::Open("qmcping", LOG_PID, LOG_LOCAL0);

  QRect  geometry(0, 0, 1920, 1200);

  string  platform = app.platformName().toStdString();
  if ((platform == "linuxfb") || (platform == "bsdfb")) {
    QScreen *screen = QGuiApplication::primaryScreen();
    geometry = screen->geometry();
    qDebug() << "Set geometry to " << geometry.width() << "x"
             << geometry.height() << '\n';
  }

  vector<string>  hosts;
  for (int arg = 1; arg < argc; ++arg) {
    hosts.push_back(argv[arg]);
  }
  Dwm::Mcping::HostPingers  hostPingers(hosts);
  g_hostPingers = &hostPingers;
  
  QMainWindow  *mainWindow = new QMainWindow();
  if ((platform == "linuxfb") || (platform == "bsdfb")) {
    mainWindow->setCursor(QCursor(Qt::BlankCursor));
  }
  mainWindow->resize(geometry.width(), geometry.height());

  QCustomPlot  *customPlot = new QCustomPlot(mainWindow);
  mainWindow->setCentralWidget(customPlot);
  
  // customPlot->setOpenGl(true);
  
  g_customPlot = customPlot;
  customPlot->resize(geometry.width(), geometry.height());
  SetCustomPlotBackground(customPlot);
  QSharedPointer<QCPAxisTickerText> xTicker(new QCPAxisTickerText);

  string  barLayerName("barLayer");
  string  boxLayerName("boxLayer");
  customPlot->addLayer(barLayerName.c_str(), 0);
  customPlot->addLayer(boxLayerName.c_str(),
                       customPlot->layer(barLayerName.c_str()));

  int  hostIndex = 1;
  for (const auto & host : hosts) {
    Dwm::Mcping::TargetPlotElements *target =
      new Dwm::Mcping::TargetPlotElements(customPlot, xTicker, hostIndex,
                                          host.c_str());
    g_targets.push_back(make_pair(host, target));
    ++hostIndex;
  }

  ConfigureXAxis(customPlot, xTicker);
  ConfigureYAxis(customPlot);

  //  packet loss graph
  customPlot->addGraph(customPlot->xAxis, customPlot->yAxis2);
  customPlot->graph(0)->setPen(QPen(Qt::green));

  ConfigureYAxis2(customPlot);
  ConfigureXAxis2(customPlot, xTicker);
  
  customPlot->xAxis->scaleRange(1.1, customPlot->xAxis->range().center());
  customPlot->xAxis2->scaleRange(1.1, customPlot->xAxis2->range().center());
  
  // customPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

  customPlot->legend->clearItems();
  customPlot->legend->setMinimumSize(200, 100);
  customPlot->legend->setBrush(QColor(0,0,0,0));
  
  customPlot->legend->addItem(new Dwm::Mcping::LegendLogo(customPlot->legend));
  customPlot->legend->setVisible(true);
  
  hostPingers.Start();
  
  mainWindow->show();

#if 0
  for (auto target : g_targets) {
    target.second->SetStatBoxBrushInactive();
  }
#endif
  QTimer  dataTimer;
  dataTimer.setInterval(750);
  QObject::connect(&dataTimer, &QTimer::timeout,
                   [] () { UpdateOneTarget(); });
  dataTimer.start();
  
  return app.exec();
}
