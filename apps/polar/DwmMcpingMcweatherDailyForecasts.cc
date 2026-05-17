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

#include "DwmMcweatherWeatherdRequest.hh"
#include "DwmMcpingUIGlobals.hh"
#include "DwmMcpingMcweatherDailyForecasts.hh"
#include "DwmMcpingWeatherUtils.hh"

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
    void McweatherDailyForecasts::Update(Credence::Peer & peer)
    {
      uint8_t  req = Mcweather::e_dailyForecasts;
      if (peer.Send(req)) {
        Mcweather::PeriodForecasts  dailyForecasts;
        if (peer.Receive(dailyForecasts)) {
          _dailyForecasts = dailyForecasts.Forecasts();
          _lastUpdated = time((time_t *)0);
        }
      }
      return;
    }

    //------------------------------------------------------------------------
    void McweatherDailyForecasts::Draw(QNanoPainter *p,
                                       float xorig, float yorig,
                                       float width, float height)
    {
      static const std::string  degreeSymbol{"\xC2\xB0"};
      if (! _dailyForecasts.empty()) {
        float  ymax = yorig + height;
        float  fontSize = width / (40 * FIRA_FONT_RATIO);
        if (fontSize * 30 > height) {
          fontSize = height / 30;
        }
        if (fontSize < 12) {
          fontSize = 12;
        }
        float  leftMargin = fontSize * 2 * FIRA_FONT_RATIO;
        float  rightMargin = fontSize * FIRA_FONT_RATIO;
        
        p->setClipRect(xorig, yorig, width, height - fontSize);
        QNanoFont  font(g_fontFiraRegular);
        font.setPixelSize(fontSize);
        p->setFont(font);
        p->setTextBaseline(QNanoPainter::BASELINE_TOP);
        p->setTextAlign(QNanoPainter::ALIGN_LEFT);
        // float  y = yorig + fontSize + _scrollOffset;
        float  y = yorig + _scrollOffset;
        float  topRectHeight = 0.0;
        for (const auto & forecast : _dailyForecasts) {
          float  x = xorig + leftMargin;
          std::string  s =
            FMT::format("{:15} {}{}  {}",
                        forecast.Name(), forecast.Temperature(),
                        degreeSymbol, forecast.ShortForecast());
          QString  title = QString::fromStdString(s);
          QString  detail = QString::fromStdString(forecast.DetailedForecast());
          font.setPixelSize(fontSize);
          p->setFont(font);
          DailyForecastRects  rect(p, x, y, width - (leftMargin + rightMargin),
                                   fontSize, title, detail);
          if (topRectHeight == 0.0) {
            topRectHeight = rect.WholeRect().height();
          }
          if (y > ymax) {
            break;
          }
#if 1
          if (forecast.IsDayTime()) {
            p->setFillStyle(g_colorWhite);
          }
          else {
            p->setFillStyle(QNanoColor(0,176,255));
          }
#endif
          p->fillText(title, rect.TitleRect().x(), rect.TitleRect().y(),
                      width - (leftMargin + rightMargin));
          // p->setFillStyle(g_colorGreen);
          p->setFillStyle(QNanoColor::fromMix(g_colorWhite, WeatherUtils::ColorForTemperature(forecast.Temperature()),
                                                0.5));
          p->fillText(detail, rect.DetailRect().x(), rect.DetailRect().y(),
                      rect.DetailRect().width());
          y += rect.WholeRect().height();
        }
        p->resetClipping();

        _scrollOffset -= (1.5 * fontSize) / PAINTS_PER_SECOND;
        if (topRectHeight + _scrollOffset < 0) {
          _scrollOffset = 0.0;
          std::rotate(_dailyForecasts.begin(), _dailyForecasts.begin() + 1,
                      _dailyForecasts.end());
        }
      }
      return;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
