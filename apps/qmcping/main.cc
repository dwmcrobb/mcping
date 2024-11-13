#include <array>
#include <iostream>
#include <map>
#include <vector>

#include <QApplication>
#include <QTimer>
#include <QtWidgets/QMainWindow>
#include <qcustomplot.h>

#include "DwmMcpingHostPingers.hh"

static std::vector<QCPStatisticalBox *>  g_statBoxes;
static QCustomPlot                      *g_customPlot = nullptr;
static Dwm::Mcping::HostPingers         *g_hostPingers = nullptr;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void SetStatBoxPens(QCPStatisticalBox *box, const QColor & color)
{
  QPen  medianPen(color);
  medianPen.setWidth(3);
  box->setMedianPen(medianPen);
  box->setWhiskerPen(medianPen);
  box->setWhiskerBarPen(medianPen);
  medianPen.setWidth(2);
  box->setPen(medianPen);
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void SetStatBoxBrush(QCPStatisticalBox *box)
{
  SetStatBoxPens(box, QColor(0,255,0,255));
  
  double  key = box->dataMainKey(0);
  double  minX = key - (box->width() / 2);
  double  maxX = key + (box->width() / 2);
  double  minY = box->data()->at(0)->lowerQuartile;
  double  maxY = box->data()->at(0)->upperQuartile;
  QPointF  topLeft = box->coordsToPixels(minX, maxY);
  QPointF  bottomRight = box->coordsToPixels(maxX, minY);
  QLinearGradient  gradient(topLeft, bottomRight);
  gradient.setColorAt(0, QColor(0, 100, 38, 255));
  gradient.setColorAt(1, QColor(0, 30, 12, 255));
  QBrush  brush(gradient);
  box->setBrush(brush);
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void SetStatBoxBrushActive(QCPStatisticalBox *box)
{
  SetStatBoxPens(box, QColor(255,255,255,255));
  double  key = box->dataMainKey(0);
  double  minX = key - (box->width() / 2);
  double  maxX = key + (box->width() / 2);
  double  minY = box->data()->at(0)->lowerQuartile;
  double  maxY = box->data()->at(0)->upperQuartile;
  QPointF  topLeft = box->coordsToPixels(minX, maxY);
  QPointF  bottomRight = box->coordsToPixels(maxX, minY);
  QLinearGradient  gradient(topLeft, bottomRight);
  gradient.setColorAt(0, QColor(0, 200, 200, 255));
  gradient.setColorAt(1, QColor(0, 60, 60, 255));
  QBrush  brush(gradient);
  box->setBrush(brush);
}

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

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void SetStatBoxOutlierStyle(QCPStatisticalBox *box)
{
  QCPScatterStyle  outlierStyle;
  outlierStyle.setShape(QCPScatterStyle::ssCircle);
  QPen  outlierPen(Qt::white);
  outlierPen.setWidth(3);
  outlierStyle.setPen(outlierPen);
  outlierStyle.setBrush(QColor(0,0,0,0));
  outlierStyle.setSize(11);
  box->setOutlierStyle(outlierStyle);
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
QCPStatisticalBox *
AddStatBox(QCustomPlot *plot, QSharedPointer<QCPAxisTickerText> xTicker,
           int index, const char *name, const std::array<double,6> & stats)
{
  plot->addLayer(name, 0);
  QCPStatisticalBox  *box = new QCPStatisticalBox(plot->xAxis, plot->yAxis);
  box->setLayer(name);
  box->layer()->setMode(QCPLayer::lmBuffered);
  SetStatBoxPens(box, QColor(0,255,0,255));
  QCPStatisticalBoxData  data(index, stats[0], stats[1], stats[2], stats[3],
                              stats[4], QVector<double>() << stats[5]);
  QCPStatisticalBoxDataContainer  dataC;
  dataC.add(data);
  box->data()->set(dataC);
  //  box->addData(index, stats[0], stats[1], stats[2], stats[3], stats[4],
  //               QVector<double>() << stats[5]);
  xTicker->addTick(index, name);
  SetStatBoxOutlierStyle(box);
  g_statBoxes.push_back(box);
  return box;
}

std::map<std::string,QCPStatisticalBox *>  g_boxes;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void UpdateStatBox(std::map<std::string,QCPStatisticalBox *>::iterator it)
{
  QCPStatisticalBox *box = it->second;
  std::array<uint32_t,5>  stats;
  Dwm::Mcping::RttDatum   lastDatum;
  double                  pktLoss;
  
  if (g_hostPingers->GetRttStats(it->first, stats, lastDatum, pktLoss)) {
    QCPStatisticalBoxData
      data(box->dataMainKey(0), stats[0] / 1000.0, stats[1] / 1000.0,
           stats[2] / 1000.0, stats[3] / 1000.0, stats[4] / 1000.0,
           QVector<double>() << lastDatum.RttUsecs() / 1000.0);
    QCPStatisticalBoxDataContainer  dataC;
    dataC.add(data);
    box->data()->set(dataC);
    SetStatBoxBrushActive(box);
    box->layer()->replot();
  }
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
void TestDataSlot()
{
  static std::map<std::string,QCPStatisticalBox *>::iterator  it =
    g_boxes.begin();
  static std::map<std::string,QCPStatisticalBox *>::iterator  previt = it;

  ++it;
  if (it == g_boxes.end()) {
    it = g_boxes.begin();
  }
  UpdateStatBox(it);
  SetStatBoxBrush(previt->second);
  previt->second->layer()->replot();
  ++previt;
  if (previt == g_boxes.end()) {
    previt = g_boxes.begin();
  }
  // g_customPlot->replot();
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
    g_boxes[host] = AddStatBox(customPlot, xTicker, hostIndex,
                               host.c_str(), { 1, 1, 1, 1, 1, 1 });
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
  customPlot->xAxis->scaleRange(1.4, customPlot->xAxis->range().center());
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
  customPlot->yAxis2->setRange(0.0, 100);
  customPlot->yAxis2->setLabel(QString::fromUtf8("packet loss (percent)"));
  customPlot->yAxis2->setLabelColor(Qt::white);
  customPlot->yAxis2->setBasePen(QPen(QColor(Qt::red)));
  customPlot->yAxis2->setTickPen(QPen(QColor(Qt::red)));
  customPlot->yAxis2->setSubTicks(true);
  customPlot->yAxis2->setSubTickPen(QPen(QColor(Qt::red)));
  customPlot->yAxis2->setTickLabelColor(QColor(255, 255, 255, 255));
  customPlot->yAxis2->setVisible(true);                                                                                          customPlot->rescaleAxes();
  customPlot->xAxis->scaleRange(1.1, customPlot->xAxis->range().center());
         
  // customPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

  hostPingers.Start();
  
  mainWindow->show();

  for (auto box : g_statBoxes) {
    SetStatBoxBrush(box);
  }
  QTimer  dataTimer;
  dataTimer.setInterval(1000);
  QObject::connect(&dataTimer, &QTimer::timeout,
                   [] () { TestDataSlot(); });
  dataTimer.start();
  
  return app.exec();
}
