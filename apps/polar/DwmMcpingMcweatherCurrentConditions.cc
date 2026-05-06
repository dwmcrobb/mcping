//===========================================================================
//  Copyright (c) Daniel W. McRobb 2026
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
//!  \file DwmMcpingMcweatherCurrentConditions.cc
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#if __has_include(<format>)
#  include <format>
#  define DWM_MCLOG_HAVE_STD_FORMAT 1
namespace FMT = std;
#endif

#ifndef DWM_MCLOG_HAVE_STD_FORMAT
#  if __has_include(<fmt/format.h>)
#    include <fmt/format.h>
#    define DWM_MCLOG_HAVE_LIBFMT 1
namespace FMT = fmt;
#  endif
#endif

#include "DwmCredencePeer.hh"
#include "DwmMcweatherWeatherdRequest.hh"
#include "DwmMcpingUIGlobals.hh"
#include "DwmMcpingMcweatherCurrentConditions.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    void McweatherCurrentConditions::Update(const std::string & server)
    {
      time_t  now = time((time_t *)0);
      if ((_lastUpdated + 900) < now) {
        Credence::Peer  peer;
        if (peer.Connect(server, 2124)) {
          Credence::KeyStash   keyStash;
          Credence::KnownKeys  knownKeys;
          if (peer.Authenticate(keyStash, knownKeys)) {
            uint8_t  req = Mcweather::e_currentConditions;
            if (peer.Send(req)) {
              std::map<std::string,Mcweather::CurrentConditions>  ccs;
              if (peer.Receive(ccs)) {
                _ccs = ccs;
              }
            }
          }
        }
        _lastUpdated = now;
      }
      return;
    }

    //------------------------------------------------------------------------
    void McweatherCurrentConditions::Draw(QNanoPainter *p,
                                          float xorig, float yorig,
                                          float height, float width)
    {
      static const std::string  degreeSymbol{"\xC2\xB0"};

      if (! _ccs.empty()) {
        float  fontSize = 32;
        QNanoFont  font(g_fontFiraRegular);
        font.setPixelSize(fontSize);
        p->setFont(font);
        p->setFillStyle(g_colorWhite);
        p->setTextBaseline(QNanoPainter::BASELINE_TOP);
        float  y = yorig;
        for (const auto & cc : _ccs) {
          float  x = xorig;
          std::string  s =
            FMT::format("{} {:3}{} {:2}% {:2} mph",
                        cc.first, cc.second.Temperature(), degreeSymbol,
                        cc.second.RelativeHumidity(),
                        cc.second.WindSpeed() != INT_MAX ?
                        cc.second.WindSpeed() : -1);
          QString  qs1 = QString::fromStdString(s);
          p->fillText(qs1, xorig, y);
          x += p->textBoundingBox(qs1, x, y).width();
          s = FMT::format(" {:3}{}", cc.second.WindChill() != INT_MAX ?
                          cc.second.WindChill() : cc.second.Temperature(),
                          degreeSymbol);
          qs1 = QString::fromStdString(s);
          p->setFillStyle(QNanoColor(0,255,255));
          p->fillText(qs1, x, y);
          x += p->textBoundingBox(qs1, x, y).width();
          s = FMT::format(" {:3}{}",
                          cc.second.HeatIndex() != INT_MAX ?
                          cc.second.HeatIndex() : cc.second.Temperature(),
                          degreeSymbol);
          qs1 = QString::fromStdString(s);
          p->setFillStyle(QNanoColor(255,255,0));
          p->fillText(qs1, x, y);
          x += p->textBoundingBox(qs1, x, y).width();
          p->setFillStyle(g_colorWhite);
          
          y += fontSize;
        }
      }
      return;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
