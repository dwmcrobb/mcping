//===========================================================================
// @(#) $Name:$
// @(#) $Id:$
//===========================================================================
//  Copyright (c) Daniel W. McRobb 2024
//  All rights reserved.
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions
//  are met:
//
//  1. Redistributions of source code must retain the above copyright
//     notice, this list of conditions and the following disclaimer.
//  2. Redistributions in binary form must reproduce the above copyright
//     notice, this list of conditions and the following disclaimer in the
//     documentation and/or other materials provided with the distribution.
//  3. The names of the authors and copyright holders may not be used to
//     endorse or promote products derived from this software without
//     specific prior written permission.
//
//  IN NO EVENT SHALL DANIEL W. MCROBB BE LIABLE TO ANY PARTY FOR
//  DIRECT, INDIRECT, SPECIAL, INCIDENTAL, OR CONSEQUENTIAL DAMAGES,
//  INCLUDING LOST PROFITS, ARISING OUT OF THE USE OF THIS SOFTWARE,
//  EVEN IF DANIEL W. MCROBB HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH
//  DAMAGE.
//
//  THE SOFTWARE PROVIDED HEREIN IS ON AN "AS IS" BASIS, AND
//  DANIEL W. MCROBB HAS NO OBLIGATION TO PROVIDE MAINTENANCE, SUPPORT,
//  UPDATES, ENHANCEMENTS, OR MODIFICATIONS. DANIEL W. MCROBB MAKES NO
//  REPRESENTATIONS AND EXTENDS NO WARRANTIES OF ANY KIND, EITHER
//  IMPLIED OR EXPRESS, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
//  WARRANTIES OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE,
//  OR THAT THE USE OF THIS SOFTWARE WILL NOT INFRINGE ANY PATENT,
//  TRADEMARK OR OTHER RIGHTS.
//===========================================================================

//---------------------------------------------------------------------------
//!  \file polar.cc
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

extern "C" {
  #include <unistd.h>
}

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <string>
#include <utility>
#include <vector>

#include <QGuiApplication>
#include <QTimer>

#include "DwmMcpingArpScanner.hh"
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
      std::sort(pingStats.begin(), pingStats.end(),
                [] (const auto & a, const auto & b)
                { return (a.rttStats[2] < b.rttStats[2]); });
      g_polarWindow->Update(g_hostPingers->OutPPS(), pingStats);
      std::vector<Dwm::Mcping::RttDatum>  allDatum;
      g_hostPingers->GetAllDatum(allDatum);
      g_polarWindow->UpdateHistogram(allDatum);
      g_polarWindow->update();
    }
    count = 0;
  }
  else {
    ++count;
  }
  
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
int main(int argc, char *argv[])
{
#if 0
  string      scanIntf;
  extern int  optind;
  int         optChar;
  while ((optChar = getopt(argc, argv, "s:")) != -1) {
    switch (optChar) {
      case 's':
        scanIntf = optarg;
        break;
      default:
        break;
    }
  }

  if (! scanIntf.empty()) {
    Dwm::Mcping::ArpScanner  arpScanner;
    Dwm::Mcping::Config      config;
    if (arpScanner.Scan(scanIntf, config)) {
      cout << config;
    }
    return 0;
  }
#endif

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

  // g_polarWindow->resize(1920, 1200);
  g_polarWindow->resize(3840, 1600);
  g_polarWindow->setCursor(QCursor(Qt::BlankCursor));
  g_polarWindow->show();
#if 0
  ofstream  dbstream("debug.txt");
  dbstream << g_polarWindow->width() << 'x' << g_polarWindow->height() << '\n';
  dbstream.close();
#endif
  QTimer  dataTimer;
  dataTimer.setInterval(30);
  QObject::connect(&dataTimer, &QTimer::timeout,
                   [] () { UpdateNodes(); });
  dataTimer.start();

  return app.exec();
}
