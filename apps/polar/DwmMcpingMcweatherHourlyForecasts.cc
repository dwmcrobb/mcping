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

#include "DwmMcweatherWeatherdRequest.hh"
#include "DwmMcpingMcweatherHourlyForecasts.hh"
#include "DwmMcpingCartesianPlotArea.hh"

namespace Dwm {

  namespace Mcping {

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
          for (const auto & fcast : _hourlyForecasts) {
            float  x = (clock::to_time_t(fcast.StartTime()) - _firstTime) / timeSpan;
            float  y = (fcast.Temperature() - _minY) / tempSpan;
            y = 1 - y;
            _pointRatios.push_back(QSizeF(x, y));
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
      
      if (_pointRatios.empty()) {
        return;
      }
      
      p->save();
      p->translate(xorig, yorig);
      size_t  numPoints = _pointRatios.size();

      p->fillText("HOURLY", 0, 0);
      
      CartesianPlotArea  cpArea(0, 0, width, height);
      QNanoLinearGradient  gradient(cpArea.plotArea().x(),
                                    cpArea.plotArea().y(),
                                    cpArea.plotArea().x(),
                                    cpArea.plotArea().y() + cpArea.plotArea().height(),
                                    topColor, bottomColor);
      p->setFillStyle(gradient);
      p->setStrokeStyle(gradient);
      float  dotRadius = cpArea.plotArea().width() / (numPoints * 2.0);
      p->setLineWidth(dotRadius * 2);
      
      auto   pit = _pointRatios.begin();
      float  xpos = cpArea.plotArea().x() + pit->width() * cpArea.plotArea().width();
      float  ypos = cpArea.plotArea().y() + pit->height() * cpArea.plotArea().height();
      p->beginPath();
      p->circle(xpos, ypos, dotRadius);
      p->fill();
      auto  cit = pit;
      ++cit;
      p->beginPath();
      p->moveTo(xpos, ypos);
      for (; cit != _pointRatios.end(); ++cit) {
        xpos = cpArea.plotArea().x() + cit->width() * cpArea.plotArea().width();
        ypos = cpArea.plotArea().y() + cit->height() * cpArea.plotArea().height();
        p->lineTo(xpos, ypos);
        p->moveTo(xpos, ypos);
        pit = cit;
      }
      p->fill();
      p->stroke();

      p->setLineWidth(1);
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      p->setTextAlign(QNanoPainter::ALIGN_LEFT);

      for (int lbly = _maxY; lbly >= _minY; lbly -= 5) {
        QString  lbl = QString::fromStdString(std::to_string((int)lbly) + "\xC2\xB0");
        float    lblypos = cpArea.plotArea().y() +
          ((_maxY - lbly) / (_maxY - _minY)) * cpArea.plotArea().height();
        QNanoColor  textColor =
          QNanoColor::fromMix(topColor, bottomColor,
                              (_maxY - lbly) / (_maxY - _minY));
        p->setFillStyle(textColor);
        p->setStrokeStyle(textColor);
        p->fillText(lbl, cpArea.yaxisLabelArea().x(), lblypos);
        p->beginPath();
        p->moveTo(cpArea.yaxisLabelArea().x(), lblypos);
        p->lineTo(cpArea.plotArea().x(), lblypos);
        p->stroke();
      }
      
      p->restore();
    }
    
                                        
  }  // namespace Mcping

}  // namespace Dwm
