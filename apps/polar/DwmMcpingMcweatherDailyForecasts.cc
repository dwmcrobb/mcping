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
//!  \file DwmMcpingMcweatherDailyForecasts.cc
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
#include "DwmMcpingMcweatherDailyForecasts.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    DailyForecastRects::DailyForecastRects(QNanoPainter *p,
                                           float xorig, float yorig,
                                           float maxWidth, float fontSize,
                                           const QString & title,
                                           const QString & detail)
        : _maxWidth(maxWidth), _fontSize(fontSize)
    {
      auto  titleRec = p->textBoundingBox(title, xorig, yorig, maxWidth);
      auto  detailRect = p->textBoundingBox(detail, xorig + _fontSize,
                                            yorig + titleRec.height(),
                                            maxWidth - _fontSize);
      _titleRect = QRectF(xorig, yorig, maxWidth, titleRec.height());
      _detailRect = QRectF(_titleRect.x() + _fontSize,
                           _titleRect.y() + _titleRect.height(),
                           maxWidth - _fontSize, detailRect.height());
    }
    
    //------------------------------------------------------------------------
    QRectF DailyForecastRects::WholeRect() const
    {
      QRectF  r(_titleRect.x(), _titleRect.y(), _maxWidth,
                _detailRect.height() + _titleRect.height() + (_fontSize / 2.0));
      return r;
    }
    
    //------------------------------------------------------------------------
    void McweatherDailyForecasts::Update(const std::string & server)
    {
      time_t  now = time((time_t *)0);
      if ((_lastUpdated + 900) < now) {
        Credence::Peer  peer;
        if (peer.Connect(server, 2124)) {
          Credence::KeyStash   keyStash;
          Credence::KnownKeys  knownKeys;
          if (peer.Authenticate(keyStash, knownKeys)) {
            uint8_t  req = Mcweather::e_dailyForecasts;
            if (peer.Send(req)) {
              Mcweather::PeriodForecasts  dailyForecasts;
              if (peer.Receive(dailyForecasts)) {
                _dailyForecasts = dailyForecasts;
              }
            }
          }
        }
        _lastUpdated = now;
      }
      return;
    }

    //------------------------------------------------------------------------
    void McweatherDailyForecasts::Draw(QNanoPainter *p,
                                       float xorig, float yorig,
                                       float width, float height)
    {
      static const std::string  degreeSymbol{"\xC2\xB0"};
      if (! _dailyForecasts.Forecasts().empty()) {
        p->setClipRect(xorig, yorig, width, height);
        float  ymax = yorig + height;
        float  fontSize = 28;
        QNanoFont  font(g_fontFiraRegular);
        font.setPixelSize(fontSize);
        p->setFont(font);
        p->setTextBaseline(QNanoPainter::BASELINE_TOP);
        p->setTextAlign(QNanoPainter::ALIGN_LEFT);
        float  y = yorig + fontSize;
        for (const auto & forecast : _dailyForecasts.Forecasts()) {
          float  x = xorig;
          std::string  s =
            FMT::format("{:15} {}{}  {}",
                        forecast.Name(), forecast.Temperature(),
                        degreeSymbol, forecast.ShortForecast());
          QString  title = QString::fromStdString(s);
          QString  detail = QString::fromStdString(forecast.DetailedForecast());
          font.setPixelSize(fontSize);
          p->setFont(font);
#if 1
          DailyForecastRects  rect(p, x, y, width, fontSize, title, detail);
          if (y + rect.WholeRect().height() > ymax) {
            break;
          }
          if (forecast.IsDayTime()) { p->setFillStyle(g_colorWhite); }
          else                      { p->setFillStyle(QNanoColor(128,128,255)); }
          p->fillText(title, rect.TitleRect().x(), rect.TitleRect().y(), width);
          p->setFillStyle(g_colorGreen);
          p->fillText(detail, rect.DetailRect().x(), rect.DetailRect().y(),
                      rect.DetailRect().width());
          y += rect.WholeRect().height();
#else
          auto  bbox = p->textBoundingBox(qs, x, y, width);
          bbox.setHeight(bbox.height() + fontSize/5);
          if (y + bbox.height() > ymax) {
            break;
          }
          if (forecast.IsDayTime()) { p->setFillStyle(g_colorWhite); }
          else                      { p->setFillStyle(QNanoColor(128,128,255)); }
          p->fillText(qs, x, y, width);
          y += bbox.height();
          qs = QString::fromStdString(forecast.DetailedForecast());
          font.setPixelSize(fontSize * .8);
          p->setFont(font);
          bbox = p->textBoundingBox(qs, x + fontSize, y,
                                    width - fontSize);
          bbox.setHeight(bbox.height() + fontSize / 2);
          if (y + bbox.height() > ymax) {
            break;
          }
          p->setFillStyle(g_colorGreen);
          p->fillText(qs, x + fontSize, y, width - fontSize);
          y += bbox.height();
#endif
        }
        p->resetClipping();
      }
      return;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
