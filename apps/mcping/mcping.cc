//===========================================================================
//  Copyright (c) Daniel W. McRobb 2024, 2026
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
//!  \file mcping.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <atomic>
#include <iostream>
#include <map>
#include <boost/asio.hpp>

extern "C" {
  #include <locale.h>
  #include <sys/ioctl.h>
  #include <sys/select.h>
  #include <unistd.h>
  #include <curses.h>
}

#include "DwmSignal.hh"
#include "DwmMcpingArpScanner.hh"
#include "DwmMcpingHostPingers.hh"
#include "DwmMcpingHostsWindow.hh"

static std::atomic<bool>  g_needResize = false;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static void SigWinchHandler(int sigNum)
{
  if (SIGWINCH == sigNum) {
    g_needResize = true;
  }
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static void ResizeWindows(Dwm::Mcping::HostsWindow & hostsWindow)
{
  struct winsize   size;
  ioctl(fileno(stdout), TIOCGWINSZ, (char*) &size);
  resizeterm(size.ws_row, size.ws_col);
  getmaxyx(stdscr, LINES, COLS);
  hostsWindow.Resize();
  return;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
static bool UserInput()
{
  bool    rc = false;
  fd_set  readfds;
  FD_ZERO(&readfds);
  FD_SET(STDIN_FILENO, &readfds);
  struct timeval  timeOut = { 1, 0 };
  if (select(STDIN_FILENO+1, &readfds, nullptr, nullptr, &timeOut) > 0) {
    if (FD_ISSET(STDIN_FILENO, &readfds)) {
      rc = true;
    }
  }
  return rc;
}

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
int main(int argc, char *argv[])
{
  std::string  scanIntf;
  extern int   optind;
  int          optChar;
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
      std::cout << config;
    }
    return 0;
  }

  std::vector<std::string>  hosts;
  for (int arg = 1; arg < argc; ++arg) {
    hosts.push_back(argv[arg]);
  }
  if (hosts.empty()) {
    return 1;
  }

  setlocale(LC_ALL, "");
  initscr();
  noecho();
  nodelay(stdscr, true);
  keypad(stdscr, true);
  start_color();
  curs_set(0);

  Dwm::Mcping::HostsWindow  hostsWin(hosts);

  Dwm::Signal sigWinch(SIGWINCH);
  sigWinch.PushHandler(SigWinchHandler);

  Dwm::Mcping::HostPingers  hostPingers(hosts);
  hostPingers.Start();
  
  while (true) {
    for (const auto & host : hosts) {
      std::array<uint32_t,5>  stats;
      Dwm::Mcping::RttDatum  lastDatum;
      double  pktLoss;
      hostPingers.GetRttStats(host, stats, lastDatum, pktLoss);
      hostsWin.Update(host, stats, lastDatum, pktLoss);
    }
    if (UserInput()) {
      int  userChar = getch();
      switch (userChar) {
        case 'q':
          hostPingers.Stop();
          endwin();
          exit(0);
          break;
        default:
          break;
      }
    }
    if (g_needResize) {
      ResizeWindows(hostsWin);
      g_needResize = false;
    }
  }
}
