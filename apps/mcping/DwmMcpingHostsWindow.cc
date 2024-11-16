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

#include <sstream>

#include "DwmMcpingColorPairs.hh"
#include "DwmMcpingHostsWindow.hh"

namespace Dwm {

  namespace Mcping {

    using namespace std;
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    HostsWindow::HostsWindow(const vector<string> & hosts)
        : _hostToLine(), _contentLength(0), _scrollPos(0)
    {
      int  h, w;
      getmaxyx(stdscr, h, w);
      _win = newwin(h - 2, w, 1, 0);
      wattrset(_win, COLOR_PAIR(ColorPairs::Pair("white")));
      
      array<uint32_t,5>  stats{0, 0, 0, 0, 0};
      RttDatum           datum;
      double             pktLoss{0.0};
      int                line = 0;
      wmove(_win, 0, 0);
      for (const auto & host : hosts) {
        _hostToLine[host] = line++;
        DrawHostLine(host, stats, datum, pktLoss);
      }
      wclrtobot(_win);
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
      DrawHostLine(host, stats, lastDatum, pktLoss);
      wrefresh(_win);      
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
        wclrtoeol(_win);
        wmove(_win, it->second, 0);
        waddstr(_win, it->first.c_str());
        ostringstream os;
        os << stats[0] << '/' << stats[1] << '/' << stats[2]
           << '/' << stats[3] << '/' << stats[3]
           << ' ' << lastDatum.RttUsecs() / 1000.0
           << ' ' << pktLoss;
        wmove(_win, it->second, 40);
        waddstr(_win, os.str().c_str());
      }
      return;
    }
    
    
  }  // namespace Mcping

}  // namespace Dwm
