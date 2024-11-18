//===========================================================================
// @(#) $DwmPath$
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
//!  \file DwmMcpingHostsWindow.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <cstdio>
#include <iomanip>
#include <sstream>

#include "DwmPortability.hh"
#include "DwmMcpingColorPairs.hh"
#include "DwmMcpingHostsWindow.hh"

#ifdef DWM_HAVE_STD_FORMAT
    #include <format>
    namespace fmt = std;
#elif defined(DWM_HAVE_LIBFMT)
    #include <fmt/format.h>
#else
#error "Need std::format or fmt::format!"
#endif

namespace Dwm {

  namespace Mcping {

    using namespace std;

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    const unordered_map<string,string> HostsWindow::_columnColors = {
      { "host",   "brightwhite"  },
      { "min",    "brightgreen"  },
      { "25th",   "brightyellow" },
      { "median", "brightwhite"  },
      { "75th",   "brightyellow" },
      { "95th",   "brightgreen"  },
      { "latest", "brightwhite"  },
      { "% loss", "brightred"    }
    };

    const unordered_map<string,int>  HostsWindow::_columnOffsets = {
      { "min",    -49 },
      { "25th",   -42 },
      { "median", -35 },
      { "75th",   -28 },
      { "95th",   -21 },
      { "latest", -14 },
      { "% loss",  -7 }
    };

    const unordered_map<string,string>  HostsWindow::_columnLabels = {
      { "min",    "  min " },
      { "25th",   " 25th " },
      { "median", "median" },
      { "75th",   " 75th " },
      { "95th",   " 95th " },
      { "latest", "latest" },
      { "% loss", "%loss"  }
    };
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    HostsWindow::HostsWindow(const vector<string> & hosts)
        : _hostToLine(), _contentLength(0), _scrollPos(0)
    {
      getmaxyx(stdscr, _height, _width);
      _win = newwin(_height - 2, _width, 1, 0);
      wattrset(_win, COLOR_PAIR(ColorPairs::Pair("white")));
      
      array<uint32_t,5>  stats{0, 0, 0, 0, 0};
      RttDatum           datum;
      double             pktLoss{0.0};
      int                line = 1;
      wmove(_win, 0, 0);
      wattrset(_win, COLOR_PAIR(ColorPairs::Pair("white"))
               | A_UNDERLINE);
      waddstr(_win, "host                          ");
      wattrset(_win, COLOR_PAIR(ColorPairs::Pair("white")));
      for (const auto & host : hosts) {
        _hostToLine[host] = line++;
        DrawHostLine(host, stats, datum, pktLoss);
      }
      wclrtobot(_win);
      for (auto col : _columnOffsets) {
        wmove(_win, 1, _width + (col.second - 1));
        wvline(_win, ACS_VLINE, hosts.size());
        wmove(_win, 0, _width + col.second);
        auto  cit = _columnColors.find(col.first);
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(cit->second))
                 | A_UNDERLINE);
        auto  lit = _columnLabels.find(col.first);
        waddstr(_win, lit->second.c_str());
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair("white")));
      }

      wrefresh(_win);
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    HostsWindow::~HostsWindow()
    {}

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostsWindow::Update(const string & host,                         
                             const array<uint32_t,5> & stats,
                             const RttDatum & lastDatum,
                             double pktLoss)
    {
      DrawColumnTitles();
      DrawHostLine(host, stats, lastDatum, pktLoss);
      wrefresh(_win);      
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostsWindow::DrawColumnTitles()
    {
      wmove(_win, 0, 0);
      wattrset(_win, COLOR_PAIR(ColorPairs::Pair("brightwhite"))
               | A_UNDERLINE);
      waddstr(_win, "host                          ");
      wattrset(_win, COLOR_PAIR(ColorPairs::Pair("white")));
      for (auto col : _columnOffsets) {
        wmove(_win, 1, _width + (col.second - 1));
        wvline(_win, ACS_VLINE, _hostToLine.size());
        wmove(_win, 0, _width + col.second);
        auto  cit = _columnColors.find(col.first);
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(cit->second))
                 | A_UNDERLINE);
        auto  lit = _columnLabels.find(col.first);
        waddstr(_win, lit->second.c_str());
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair("white")));
      }
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostsWindow::DrawHostLine(const string & host,
                                   const array<uint32_t,5> & stats,
                                   const RttDatum & lastDatum,
                                   double pktLoss)
    {
      auto  it = _hostToLine.find(host);
      if (it != _hostToLine.end()) {
        wmove(_win, it->second, 0);
        waddstr(_win, it->first.c_str());

        auto  colit = _columnOffsets.find("min");

        wmove(_win, it->second, _width + colit->second + 1);
        auto  clrit = _columnColors.find("min");
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(clrit->second)));
        waddstr(_win, fmt::format("{:4.4g}", stats[0]/1000.0).c_str());
        
        colit = _columnOffsets.find("25th");
        wmove(_win, it->second, _width + colit->second + 1);
        clrit = _columnColors.find("25th");
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(clrit->second)));
        waddstr(_win, fmt::format("{:4.4g}", stats[1]/1000.0).c_str());

        colit = _columnOffsets.find("median");
        wmove(_win, it->second, _width + colit->second + 1);
        clrit = _columnColors.find("median");
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(clrit->second)));
        waddstr(_win, fmt::format("{:4.4g}",  stats[2]/1000.0).c_str());

        colit = _columnOffsets.find("75th");
        wmove(_win, it->second, _width + colit->second + 1);
        clrit = _columnColors.find("75th");
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(clrit->second)));
        waddstr(_win, fmt::format("{:4.4g}",  stats[3]/1000.0).c_str());

        colit = _columnOffsets.find("95th");
        wmove(_win, it->second, _width + colit->second + 1);
        clrit = _columnColors.find("95th");
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(clrit->second)));
        waddstr(_win, fmt::format("{:4.4g}",  stats[4]/1000.0).c_str());

        colit = _columnOffsets.find("latest");
        wmove(_win, it->second, _width + colit->second + 1);
        clrit = _columnColors.find("latest");
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(clrit->second)));
        double  lastRtt = lastDatum.RttUsecs()/1000.0;
        waddstr(_win, fmt::format("{:4.4g}", lastRtt).c_str());

        colit = _columnOffsets.find("% loss");
        wmove(_win, it->second, _width + colit->second + 1);
        clrit = _columnColors.find("% loss");
        wattrset(_win, COLOR_PAIR(ColorPairs::Pair(clrit->second)));
        if (pktLoss > 0) {
          waddstr(_win, fmt::format("{:3.0f}", pktLoss).c_str());
        }
        else {
          waddstr(_win, "   ");
        }
      }

      wattrset(_win, COLOR_PAIR(ColorPairs::Pair("white")));
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostsWindow::Resize()
    {
      wresize(_win, LINES - 2, COLS);
      _width = COLS;
      mvwin(_win, 1, 0);
      wclear(_win);
    
      return;
    }
    
    
  }  // namespace Mcping

}  // namespace Dwm
