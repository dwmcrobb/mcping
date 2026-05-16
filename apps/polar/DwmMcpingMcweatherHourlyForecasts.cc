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
#include "DwmMcpingWeatherIcons.hh"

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
      using  ColorEntry = std::pair<int,QNanoColor>;
      
      static const  std::array<ColorEntry,6>  k_colors = {{
        { 0,   QNanoColor(224,0,224) },  // purple
        { 35,  QNanoColor(0,176,255) },  // blue
        { 55,  QNanoColor(0,255,0)   },  // green
        { 70,  QNanoColor(255,255,0) },  // yellow
        { 85,  QNanoColor(255,165,0) },  // orange
        { 100, QNanoColor(255,0,0)   }   // red
      }};

      for (size_t col = 0; col < k_colors.size() - 1; ++col) {
        for (size_t i = k_colors[col].first; i < k_colors[col+1].first; ++i) {
          float  mix = ((i - k_colors[col].first)
                        / (k_colors[col+1].first - (k_colors[col].first + 1.0)));
          _tempColors[i] = QNanoColor::fromMix(k_colors[col].second,
                                               k_colors[col+1].second,
                                               mix);
        }
      }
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
          _precipRatios.clear();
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
            y = 1 - fcast.PrecipProbability()/100.0;
            _precipRatios.push_back(QSizeF(x, y));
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
      // static QNanoFont         font(g_fontFiraRegular);
      static QNanoFont         font(QNanoFont::DEFAULT_FONT_NORMAL);
      
      if (_pointRatios.empty()) {
        return;
      }
      
      p->save();
      p->translate(xorig, yorig);
      size_t  numPoints = _pointRatios.size();

      WeatherPlotArea  wpArea(0, 0, width, height);
      p->setFillStyle(QNanoColor(0,0,0));
      p->fillRect(wpArea.titleArea());

      p->setLineWidth(1);
      p->setStrokeStyle(QNanoColor(128,128,128));
      p->beginPath();
      p->moveTo(wpArea.area().x() + wpArea.area().width(),
                wpArea.area().y());
      p->lineTo(wpArea.area().x(), wpArea.area().y());
      p->lineTo(wpArea.area().x(), wpArea.area().y() + wpArea.area().height());
      for (const auto & marker : _midnightMarkers) {
        float  markerx = wpArea.plotArea().x()
          + (marker * wpArea.plotArea().width());
        p->moveTo(markerx, wpArea.plotArea().y() - wpArea.titleArea().height());
        p->lineTo(markerx, wpArea.plotArea().y() + wpArea.plotArea().height());
      }
      p->stroke();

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
      p->moveTo(xpos, ypos);
      for (; cit != _pointRatios.end(); ++cit) {
        p->beginPath();
        p->moveTo(xpos, ypos);
        xpos = wpArea.plotArea().x() + cit->second.width() * wpArea.plotArea().width();
        ypos = wpArea.plotArea().y() + cit->second.height() * wpArea.plotArea().height();
        p->setFillStyle(ColorForTemp(cit->first));
        p->setStrokeStyle(ColorForTemp(cit->first));
        p->lineTo(xpos, ypos);
        p->stroke();
        // p->moveTo(xpos, ypos);
        pit = cit;
      }

      //  precipitation probability
      float  rectWidth = wpArea.plotArea().width() / _precipRatios.size();
      p->setFillStyle(QNanoColor(0,176,255,128));
      p->beginPath();
      for (const auto & precRatio : _precipRatios) {
        float  rectX = wpArea.plotArea().x()
          + (precRatio.width() * wpArea.plotArea().width())
          - rectWidth / 2;
        float  rectY = (wpArea.plotArea().y() +
                        (precRatio.height() * wpArea.plotArea().height()));
        float  rectHeight = (wpArea.plotArea().y()
                             + wpArea.plotArea().height()) - rectY;
        p->rect(rectX, rectY, rectWidth, rectHeight);
      }
      p->fill();
      
      p->setLineWidth(1);
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      p->setTextAlign(QNanoPainter::ALIGN_CENTER);
      font.setPixelSize(wpArea.yaxisLabelFontSize());
      p->setFont(font);
      
      for (int lbly = _maxY; lbly >= _minY; lbly -= 10) {
        QString  lbl = QString::fromStdString(std::to_string((int)lbly) + "\xC2\xB0");
        float    lblypos = wpArea.plotArea().y() +
          ((_maxY - lbly) / (_maxY - _minY)) * wpArea.plotArea().height();
        QNanoColor  textColor = ColorForTemp(lbly);
        p->setFillStyle(textColor);
        p->setStrokeStyle(textColor);
#if 0
        p->fillText(lbl, wpArea.yaxisLabelArea().x()
                    + wpArea.yaxisLabelArea().width() / 2, lblypos);
#endif
        p->fillText(lbl, wpArea.yaxis2LabelArea().x()
                    + wpArea.yaxis2LabelArea().width() / 2, lblypos);
        p->beginPath();
        p->moveTo(wpArea.yaxisLabelArea().x(), lblypos);
        p->lineTo(wpArea.plotArea().x(), lblypos);
        p->stroke();
      }

      {
        p->setFillStyle(QNanoColor(0,176,255,255));
        p->setTextAlign(QNanoPainter::ALIGN_LEFT);
        static const QString  lbls[3] = {
          QString("100%"), QString("50%"), QString("0%")
        };
        float  offset = wpArea.yaxisLabelFontSize() * FIRA_FONT_RATIO / 3;
        float  lblx = wpArea.yaxisLabelArea().x() + offset;
        p->fillText(lbls[0], lblx, wpArea.plotArea().y());
        p->fillText(lbls[1], lblx, wpArea.plotArea().y()
                    + (wpArea.plotArea().height() / 2));
        p->fillText(lbls[2], lblx, wpArea.plotArea().y()
                    + wpArea.plotArea().height());
      }
      
      p->setFillStyle(g_colorWhite);
      font.setPixelSize(wpArea.yaxisLabelFontSize());
      p->setFont(font);
      p->setTextBaseline(QNanoPainter::BASELINE_TOP);
      p->setTextAlign(QNanoPainter::ALIGN_CENTER);
      
      for (const auto & day : _dayData) {
        float  lblx = wpArea.plotArea().x()
          + (day.second.x * wpArea.plotArea().width());
        if (lblx >= wpArea.plotArea().x() + wpArea.plotArea().width()) {
          break;
        }
        p->fillText(day.second.dayOfWeek.c_str(),
                    wpArea.plotArea().x() + (day.second.x * wpArea.plotArea().width()),
                    wpArea.titleArea().y() + 1 + (wpArea.titleFontSize() / 5));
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
                    wpArea.titleArea().y() + 1 + wpArea.yaxisLabelFontSize() * 1.3);
        p->setFillStyle(ColorForTemp(day.second.lowTemp));
        QString  qsl(FMT::format("{}\xC2\xB0", day.second.lowTemp).c_str());
        p->fillText(qsl,
                    wpArea.plotArea().x() + day.second.x * wpArea.plotArea().width(),
                    wpArea.xaxisLabelArea().y() + 1 + (wpArea.xaxisLabelFontSize() / 4));
      }

#if 0
      DrawRainCloud(p, wpArea.plotArea().x(), wpArea.plotArea().y(),
                    wpArea.plotArea().width() / 9, wpArea.plotArea().width() / 18);
      DrawLightning(p, wpArea.plotArea().x() + wpArea.plotArea().width() / 36,
                    wpArea.plotArea().y() + wpArea.plotArea().width() / 36,
                    wpArea.plotArea().width() / 36,
                    wpArea.plotArea().width() / 9);
      DrawCloud(p, wpArea.plotArea().x(), wpArea.plotArea().y(),
                wpArea.plotArea().width() / 9, wpArea.plotArea().width() / 18,
                g_colorWhite);
      DrawRainDrop(p, wpArea.plotArea().x() + wpArea.plotArea().width() / 18,
                   wpArea.plotArea().y(),
                   wpArea.plotArea().width() / 36,
                   wpArea.plotArea().width() / 9);
#endif
      
      p->restore();
    }
    
                                        
  }  // namespace Mcping

}  // namespace Dwm
