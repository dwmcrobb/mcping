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
//!  @file DwmMcpingMcweatherHourlyForecasts.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <ctime>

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
#include "DwmMcpingMcweatherHourlyForecasts.hh"
#include "DwmMcpingWeatherPlotArea.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    static std::string DayOfWeek(int d)
    {
      static const std::string  days[7] = {
        "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
      };
      if (d >= 0) {
        return days[d % 7];
      }
      return days[0];
    }

    //------------------------------------------------------------------------
    McweatherHourlyForecasts::McweatherHourlyForecasts()
          : _hourlyForecasts(), _pointRatios(), _dayData(), _midnightMarkers(),
            _minTemperature(0), _maxTemperature(0), _minY(0), _maxY(100),
            _firstTime(0), _lastTime(0)
    {
      static const  std::array<QNanoColor,5>  k_colors = {
        QNanoColor(0,0,255),  // blue
        QNanoColor(0,255,0),   // green
        QNanoColor(255,255,0),  // yellow
        QNanoColor(255,165,0),  // orange
        QNanoColor(255,0,0)     // red
      };

      for (size_t i = 0; i < 50; ++i) {
        _tempColors[i] = QNanoColor::fromMix(k_colors[0], k_colors[1], i / 49.0);
      }
      for (size_t i = 50; i < 70; ++i) {
        _tempColors[i] = QNanoColor::fromMix(k_colors[1], k_colors[2],
                                             (i - 50) / 19.0);
      }
      for (size_t i = 70; i < 80; ++i) {
        _tempColors[i] = QNanoColor::fromMix(k_colors[2], k_colors[3],
                                             (i - 70) / 10.0);
      }
      for (size_t i = 80; i < _tempColors.size(); ++i) {
        _tempColors[i] = QNanoColor::fromMix(k_colors[3], k_colors[4],
                                             (i - 80) / 19.0);
      }
#if 0
      size_t degsPerMix = _tempColors.size() / (k_colors.size() - 1);
      for (size_t  col = 0; col < degsPerMix; ++col) {
        for (size_t i = 0; i < degsPerMix; ++i) {
          _tempColors[(col * degsPerMix) + i] =
            QNanoColor::fromMix(k_colors[col], k_colors[col+1],
                                (float)(i) / degsPerMix);
        }
      }
#endif
    }

    //------------------------------------------------------------------------
    const QNanoColor &
    McweatherHourlyForecasts::ColorForTemp(int temperature) const
    {
      if (temperature < 0) {
        return _tempColors[0];
      }
      else if (temperature > (_tempColors.size() - 1)) {
        return _tempColors[_tempColors.size() - 1];
      }
      return _tempColors[temperature];
    }
    
    //------------------------------------------------------------------------
    void McweatherHourlyForecasts::Update(Credence::Peer & peer)
    {
      using clock = std::chrono::system_clock;
      
      uint8_t  req = Mcweather::e_hourlyForecasts;
      if (peer.Send(req)) {
        Mcweather::PeriodForecasts  hourlyForecasts;
        if (peer.Receive(hourlyForecasts)) {
          auto  tempLess = [] (const auto & a, const auto & b)
          { return (a.Temperature() < b.Temperature()); };
          
          _hourlyForecasts = hourlyForecasts.Forecasts();
          _minTemperature = std::min_element(_hourlyForecasts.begin(),
                                             _hourlyForecasts.end(),
                                             tempLess)->Temperature();
          _minY = ((int)(_minTemperature) / 5) * 5;
          _maxTemperature = std::max_element(_hourlyForecasts.begin(),
                                             _hourlyForecasts.end(),
                                             tempLess)->Temperature();
          _maxY = ((int)(_maxTemperature + 5) / 5) * 5;
          _firstTime = clock::to_time_t(_hourlyForecasts[0].StartTime());
          _lastTime = clock::to_time_t(_hourlyForecasts.rbegin()->StartTime());

          float  timeSpan = _lastTime - _firstTime;
          float  tempSpan = _maxY - _minY;
          
          _pointRatios.clear();
          _dayData.clear();
          _midnightMarkers.clear();
          
          struct tm  tm;
          for (const auto & fcast : _hourlyForecasts) {
            time_t  t = clock::to_time_t(fcast.StartTime());
            localtime_r(&t, &tm);
            char  dayKeyBuf[9];
            strftime(dayKeyBuf, sizeof(dayKeyBuf), "%Y%m%d", &tm);
            std::string  dayKey = dayKeyBuf;
            _dayData[dayKey].lowTemp = 255;
            _dayData[dayKey].highTemp = -255;
            _dayData[dayKey].dayOfWeek = DayOfWeek(tm.tm_wday);
            _dayData[dayKey].x = -20;
          }
          
          for (const auto & fcast : _hourlyForecasts) {
            time_t  t = clock::to_time_t(fcast.StartTime());
            float  x = (t - _firstTime) / timeSpan;
            float  y = (fcast.Temperature() - _minY) / tempSpan;
            y = 1 - y;
            _pointRatios.push_back({fcast.Temperature(), QSizeF(x, y)});
            localtime_r(&t, &tm);
            char  dayKeyBuf[9];
            strftime(dayKeyBuf, sizeof(dayKeyBuf), "%Y%m%d", &tm);
            std::string  dayKey = dayKeyBuf;
            _dayData[dayKey].lowTemp =
              std::min(_dayData[dayKeyBuf].lowTemp, fcast.Temperature());
            _dayData[dayKey].highTemp =
              std::max(_dayData[dayKey].highTemp, fcast.Temperature());
            if (tm.tm_hour == 0) {
              _midnightMarkers.push_back(x);
            }
            else if (tm.tm_hour == 12) {
              _dayData[dayKeyBuf].x = x;
            }
          }
        }
      }
      return;
    }

    //------------------------------------------------------------------------
    void McweatherHourlyForecasts::Draw(QNanoPainter *p,
                                        float xorig, float yorig,
                                        float width, float height)
    {
      static const QNanoColor  topColor(255,255,0);
      static const QNanoColor  bottomColor(0,160,255);
      static QNanoFont         font(g_fontFiraRegular);
      
      if (_pointRatios.empty()) {
        return;
      }
      
      p->save();
      p->translate(xorig, yorig);
      size_t  numPoints = _pointRatios.size();

      WeatherPlotArea  wpArea(0, 0, width, height);
      QNanoLinearGradient  gradient(wpArea.plotArea().x(),
                                    wpArea.plotArea().y(),
                                    wpArea.plotArea().x(),
                                    wpArea.plotArea().y() + wpArea.plotArea().height(),
                                    topColor, bottomColor);
      p->setFillStyle(gradient);
      p->setStrokeStyle(gradient);
      float  dotRadius = wpArea.plotArea().width() / (numPoints * 2.0);
      p->setLineWidth(dotRadius * 2);
      
      auto   pit = _pointRatios.begin();
      float  xpos = wpArea.plotArea().x() + pit->second.width() * wpArea.plotArea().width();
      float  ypos = wpArea.plotArea().y() + pit->second.height() * wpArea.plotArea().height();
      p->beginPath();
      p->circle(xpos, ypos, dotRadius);
      p->fill();
      auto  cit = pit;
      ++cit;
      // p->beginPath();
      p->moveTo(xpos, ypos);
      for (; cit != _pointRatios.end(); ++cit) {
        p->beginPath();
        p->moveTo(xpos, ypos);
        xpos = wpArea.plotArea().x() + cit->second.width() * wpArea.plotArea().width();
        ypos = wpArea.plotArea().y() + cit->second.height() * wpArea.plotArea().height();
        p->setFillStyle(ColorForTemp(cit->first));
        p->setStrokeStyle(ColorForTemp(cit->first));
        p->lineTo(xpos, ypos);
        p->fill();
        p->stroke();
        // p->moveTo(xpos, ypos);
        pit = cit;
      }
      // p->fill();
      // p->stroke();

      p->setFillStyle(QNanoColor(0,0,0));
      p->fillRect(wpArea.titleArea());

      p->setLineWidth(1);
      p->beginPath();
      for (const auto & marker : _midnightMarkers) {
        float  markerx = wpArea.plotArea().x()
          + (marker * wpArea.plotArea().width());
        p->moveTo(markerx, wpArea.plotArea().y() - wpArea.titleArea().height() / 2);
        p->lineTo(markerx, wpArea.plotArea().y() + wpArea.plotArea().height());
      }
      p->fill();
      p->stroke();

      p->setLineWidth(1);
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      p->setTextAlign(QNanoPainter::ALIGN_CENTER);
#if 0
      float  fontSize = (wpArea.plotArea().width() / 80) / FIRA_FONT_RATIO;
      font.setPixelSize(fontSize);
#endif
      font.setPixelSize(wpArea.yaxisLabelFontSize());
      p->setFont(font);
      
      for (int lbly = _maxY; lbly >= _minY; lbly -= 5) {
        QString  lbl = QString::fromStdString(std::to_string((int)lbly) + "\xC2\xB0");
        float    lblypos = wpArea.plotArea().y() +
          ((_maxY - lbly) / (_maxY - _minY)) * wpArea.plotArea().height();
        QNanoColor  textColor =
          QNanoColor::fromMix(topColor, bottomColor,
                              (_maxY - lbly) / (_maxY - _minY));
        p->setFillStyle(textColor);
        p->setStrokeStyle(textColor);
        p->fillText(lbl, wpArea.yaxisLabelArea().x()
                    + wpArea.yaxisLabelArea().width() / 2, lblypos);
        p->fillText(lbl, wpArea.yaxis2LabelArea().x()
                    + wpArea.yaxis2LabelArea().width() / 2, lblypos);
        p->beginPath();
        p->moveTo(wpArea.yaxisLabelArea().x(), lblypos);
        p->lineTo(wpArea.plotArea().x(), lblypos);
        p->stroke();
      }

      p->setFillStyle(g_colorWhite);
      font.setPixelSize(wpArea.yaxisLabelFontSize());
      p->setFont(font);
      p->setTextBaseline(QNanoPainter::BASELINE_TOP);
      
      for (const auto & day : _dayData) {
        float  lblx = wpArea.plotArea().x()
          + (day.second.x * wpArea.plotArea().width());
        if (lblx >= wpArea.plotArea().x() + wpArea.plotArea().width()) {
          break;
        }
        p->fillText(day.second.dayOfWeek.c_str(),
                    wpArea.plotArea().x() + day.second.x * wpArea.plotArea().width(),
                    wpArea.titleArea().y() + 1);
      }
      font.setPixelSize(wpArea.yaxisLabelFontSize() * 1.5);
      p->setFont(font);
      for (const auto & day : _dayData) {
        float  lblx = wpArea.plotArea().x()
          + (day.second.x * wpArea.plotArea().width());
        if (lblx >= (wpArea.plotArea().x() + wpArea.plotArea().width())) {
          break;
        }
        QString  qs(FMT::format("{}\xC2\xB0", day.second.highTemp).c_str());
        p->setFillStyle(ColorForTemp(day.second.highTemp));
        p->fillText(qs,
                    wpArea.plotArea().x() + day.second.x * wpArea.plotArea().width(),
                    wpArea.titleArea().y() + 1 + wpArea.yaxisLabelFontSize() * 1.1);
        p->setFillStyle(ColorForTemp(day.second.lowTemp));
        QString  qsl(FMT::format("{}\xC2\xB0", day.second.lowTemp).c_str());
        p->fillText(qsl,
                    wpArea.plotArea().x() + day.second.x * wpArea.plotArea().width(),
                    wpArea.xaxisLabelArea().y() + 1);
      }
      p->restore();
    }
    
                                        
  }  // namespace Mcping

}  // namespace Dwm
