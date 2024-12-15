#include <string>
#include <utility>
#include <vector>

#include <QGuiApplication>
#include <QTimer>

#include "DwmMcpingPolarWindow.hh"

using namespace std;

static Dwm::Mcping::PolarWindow  *g_polarWindow = nullptr;
static Dwm::Mcping::HostPingers  *g_hostPingers = nullptr;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static void RotateNodes()
{
#if 1
  g_polarWindow->IncrementRotation();
  g_polarWindow->update();
#else
  static int  rotateCount = 0;
  static int  waitCount = 0;
  int  numHosts = g_hostPingers->NumHosts();
  if (rotateCount < (360 / numHosts)) {
    g_polarWindow->IncrementRotation();
    g_polarWindow->update();
    waitCount = 20 + rotateCount;
  }
  else {
    if (rotateCount > waitCount) {
      rotateCount = 0;
      waitCount = 0;
    }
  }
  ++rotateCount;
#endif
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static void UpdateNodes()
{
  RotateNodes();
  static int  count = 0;
  if (count >= 20) {
    vector<Dwm::Mcping::PingStats>  pingStats;
    if (g_hostPingers->GetAllPingStats(pingStats)) {
      g_polarWindow->Update(pingStats);
      g_polarWindow->update();
    }
    count = 0;
  }
  ++count;
  
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
int main(int argc, char *argv[])
{
  Q_INIT_RESOURCE(libqnanopainterdata);

  QGuiApplication::setSetuidAllowed(true);
  QGuiApplication  app(argc, argv);

  vector<string>  hosts;
  for (int arg = 1; arg < argc; ++arg) {
    hosts.push_back(argv[arg]);
  }
  Dwm::Mcping::HostPingers  hostPingers(hosts);
  g_hostPingers = &hostPingers;

  hostPingers.Start();

  g_polarWindow = new Dwm::Mcping::PolarWindow();

  g_polarWindow->resize(1200, 1200);
  g_polarWindow->show();

  QTimer  dataTimer;
  dataTimer.setInterval(50);
  QObject::connect(&dataTimer, &QTimer::timeout,
                   [] () { UpdateNodes(); });
  dataTimer.start();

  return app.exec();
}
