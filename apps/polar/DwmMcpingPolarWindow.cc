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
//!  \file DwmMcpingPolarWindow.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <chrono>
#include <cmath>
#include <fstream>
#include <thread>

#include "DwmPortability.hh"
#include "DwmMcpingPolarWindow.hh"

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

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static float toLogScale(float value, float size, float fraction = 0.12)
    {
      float  rc = 0;
      if (value != 0) {
        rc = (log10f(value) + 2) * fraction * size;
      }
      return rc;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    PolarWindow::PolarWindow()
        : _rotationDegrees(0.0), _tableFont("/home/dwm/.fonts/Menlo.ttc"),
          _currentTime(true), _coreTemp(0.0), _cpuUtil(0.0), _outpps(0)
    {
      setFillColor("#000000");
      // _tableFont.setPixelSize(16);
      _tableFont.setPixelSize(32);
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::paint(QNanoPainter *p)
    {
      float  size = std::min(width(), height());
      QPointF  center(height() / 2, height() / 2);

      p->setFillStyle("#000000");
      p->fillRect(0, 0, width(), height());

      QNanoRadialGradient gradient1(center.x(), center.y(), size*0.5);
      gradient1.setStartColor("#002040");
      gradient1.setEndColor("#000000");
      p->beginPath();
#if 1
      p->circle(center, size*0.48);
#else
      p->circle(center, size*0.45);
#endif
      p->setFillStyle(gradient1);
      p->fill();
      
      PaintRttGrid(p, size, center);
      // PaintPktLossGrid(p, size, center);
      if (! _data.empty()) {
        QNanoFont font(QNanoFont::DEFAULT_FONT_BOLD);
        font.setPixelSize(32);
        p->setFont(font);
        DrawStatsTable(p);
        DrawHistogram(p);
      }
      DrawNodes(p);
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::PaintRttGrid(QNanoPainter *p, float size,
                                   const QPointF & center)
    {
      DrawClock(p, size, center);
      p->setLineWidth(2);
      p->setStrokeStyle("#006000");
      p->setFillStyle("#006000");
#if 1
      for (int i = 0; i < 4; ++i) {
#else
      for (int i = 0; i < 5; ++i) {
#endif
        p->beginPath();
#if 1
        p->circle(center, size * (i+1) * .12);
#else
        p->circle(center, size * (i+1) * .09);
#endif
        p->stroke();
      }
      QNanoFont font(QNanoFont::DEFAULT_FONT_BOLD);
      font.setPixelSize(20);
      p->setFont(font);
#if 1
      p->fillText("0.1", center.x(), center.y() + (size * .12 * -1) - 2);
      p->fillText("1",   center.x(), center.y() + (size * .24 * -1) - 2);
      p->fillText("10",  center.x(), center.y() + (size * .36 * -1) - 2);
      p->fillText("100", center.x(), center.y() + (size * .48 * -1) - 2);
#else
      p->fillText("0.1",  center.x(), center.y() + (size * .09 * -1) - 2);
      p->fillText("1",    center.x(), center.y() + (size * .18 * -1) - 2);
      p->fillText("10",   center.x(), center.y() + (size * .27 * -1) - 2);
      p->fillText("100",  center.x(), center.y() + (size * .36 * -1) - 2);
      p->fillText("1000", center.x(), center.y() + (size * .45 * -1) - 2);
#endif
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::PaintPktLossGrid(QNanoPainter *p, float size,
                                       const QPointF & center)
    {
      p->setLineWidth(2);
      p->setStrokeStyle("#600000");
      for (int i = 0; i < 2; ++i) {
        p->beginPath();
        p->circle(center, size * (i+1) * .16);
        p->stroke();
      }
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawSecondHand(QNanoPainter *p,
                                     float size, const QPointF & center,
                                     const struct tm & tms)
    {
      QNanoRadialGradient  gradient(center.x(), center.y(), size * 0.48);
      gradient.setStartColor(QNanoColor(0,64,0,128));
      gradient.setEndColor(QNanoColor(0,160,0,160));
      p->setFillStyle(gradient);
      
      TimeValue64  now(true);
      if (now > _currentTime) {
        _currentTime = now;
      }
      TimeValue  handsecs(_currentTime.Secs() % 60, _currentTime.Usecs());
      float secDeg = ((double)(handsecs) * 6) - 90;
      _secHandRad = (secDeg * M_PI) / 180.0;
      
      p->beginPath();
      p->arc(center.x(), center.y(), toLogScale(100, size),
             _secHandRad - M_PI/360.0, _secHandRad + M_PI/360.0);
      p->arc(center.x(), center.y(), 10,
             _secHandRad + M_PI_2, _secHandRad - M_PI_2, QNanoPainter::WINDING_CW);
      p->closePath();
      p->fill();
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawMinuteHand(QNanoPainter *p,
                                     float size, const QPointF & center,
                                     const struct tm & tms)
    {
      QNanoRadialGradient  gradient(center.x(), center.y(), size*0.5);
      gradient.setStartColor(QNanoColor(0,255,0,96));
      gradient.setEndColor(QNanoColor(0,255,0,160));
      p->setFillStyle(gradient);
      float  minDeg = (tms.tm_min * 6) + (tms.tm_sec * 0.1) - 90;
      float  minRad = (minDeg * M_PI) / 180.0;
      p->beginPath();
      p->arc(center.x(), center.y(), size * .48,
             minRad - M_PI/180, minRad + M_PI/180);
      p->arc(center.x(), center.y(), toLogScale(0.02, size),
             minRad + M_PI_2, minRad - M_PI_2, QNanoPainter::WINDING_CW);
      p->closePath();
      p->fill();
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawHourHand(QNanoPainter *p,
                                   float size, const QPointF & center,
                                   const struct tm & tms)
    {
      QNanoRadialGradient  gradient(center.x(), center.y(), size * 0.25);
      gradient.setStartColor(QNanoColor(0,192,96,96));
      gradient.setEndColor(QNanoColor(0,192,96,160));
      p->setFillStyle(gradient);
      float  hourDeg = ((tms.tm_hour % 12) * 30.0) + (tms.tm_min * 0.5);
      hourDeg -= 90;
      float  hourRad = (hourDeg * M_PI) / 180.0;
      p->setStrokeStyle("#606000");
      p->beginPath();
      p->arc(center.x(), center.y(), toLogScale(3.0, size),
             hourRad - M_PI/180.0, hourRad + M_PI/180.0);
      p->arc(center.x(), center.y(), toLogScale(0.02, size),
             hourRad + M_PI_2, hourRad - M_PI_2, QNanoPainter::WINDING_CW);
      p->closePath();
      p->fill();
      // p->stroke();
      
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawClockTickMarks(QNanoPainter *p, float size,
                                         const QPointF & center)
    {
      p->save();
      p->setStrokeStyle("#006060");
      p->translate(center.x(), center.y());
      for (int i = 0; i < 360; i += 6) {
        p->beginPath();
        if ((i % 30) == 0) {
          p->setLineWidth(8);
          p->moveTo(toLogScale(70, size), 0);
        }
        else {
          p->setLineWidth(2);
          p->moveTo(toLogScale(80, size), 0);
        }
        p->lineTo(toLogScale(100, size), 0);
        p->stroke();
        p->rotate(M_PI / 30.0);
      }
      p->restore();
      return;
    }
      
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawClock(QNanoPainter *p, float size,
                                const QPointF & center)
    {
      time_t  now = time((time_t *)0);
      struct tm  tm;
      localtime_r(&now, &tm);
      p->setFillStyle("#60FF60");
      QNanoFont font(QNanoFont::DEFAULT_FONT_BOLD);
      font.setPixelSize(size / 12.5);
      p->setFont(font);
      p->fillText(FMT::format("{:2d}:{:02d}",tm.tm_hour,tm.tm_min).c_str(),
                  4, size / 12.5 + 4);
      
      p->setLineWidth(4);
      DrawClockTickMarks(p, size, center);
      DrawMinuteHand(p, size, center, tm);
      DrawHourHand(p, size, center, tm);
      DrawSecondHand(p, size, center, tm);
      _binaryClock.paint(p, size, tm);

      DrawCPUUtil(p, size, font);
#ifdef __linux__
      DrawCoreTemp(p, size);
#endif
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::DrawCPUUtil(QNanoPainter *p, float size,
                                  QNanoFont & font)
    {
      static const QNanoColor  greenColor(0,255,0), redColor(255,0,0);
      float  fontSize = size / 37.5;
      font.setPixelSize(fontSize);
      p->setFont(font);
#if 0
      p->setFillStyle("#00B0FF");
      p->fillText(FMT::format("{} pps", _outpps).c_str(),
                  size * .75, size - ((size * 2) / 37.5));
#endif 
      p->fillText(FMT::format("CPU {:3.1f}%",_cpuUtil).c_str(),
                  size * .75, size - (size / 37.5));

      QNanoLinearGradient  radtempgrad(size * .5, size, size, size / 2,
                                       greenColor, redColor);
      p->setFillStyle(radtempgrad);
      p->setStrokeStyle(radtempgrad);
      p->beginPath();
      p->arc(size / 2, size / 2, size *.49, M_PI / 2,
             (M_PI / 2) - (_cpuUtil / 100.0) * (M_PI / 2),
             QNanoPainter::WINDING_CCW);
      p->arc(size / 2, size / 2, size * .48,
             (M_PI / 2) - (_cpuUtil / 100.0) * (M_PI / 2), M_PI	/ 2,
             QNanoPainter::WINDING_CW);
      p->closePath();
      p->stroke();
      p->fill();
      
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::DrawCoreTemp(QNanoPainter *p, float size)
    {
      QNanoColor  greenColor(0,255,0), redColor(255,0,0);
      QNanoColor  textColor = QNanoColor::fromMix(greenColor, redColor,
                                                  _coreTemp / 90.0);
      p->setFillStyle(textColor);
      p->fillText(FMT::format("core {:3.1f}\xc2\xb0 C",_coreTemp).c_str(),
                  size * .75, (size / 37.5) + 1);
      QNanoLinearGradient  radtempgrad(size * .5, 0, size, size / 2,
                                       greenColor, redColor);
      p->setFillStyle(radtempgrad);
      p->setStrokeStyle(radtempgrad);
      p->beginPath();
      p->arc(size / 2, size / 2, size / 2, -M_PI / 2,
             (-M_PI / 2) + (_coreTemp * M_PI) / 180, QNanoPainter::WINDING_CW);
      p->arc(size / 2, size / 2, size * .48,
             (-M_PI / 2) + (_coreTemp * M_PI) / 180, -M_PI / 2,
             QNanoPainter::WINDING_CCW);
      p->closePath();
      p->stroke();
      p->fill();
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::DrawStatsTableRow(QNanoPainter *p, int x, int y,
                                        const PingStats & pingData)
    {
      p->setFillStyle("#B0FFB0");
      p->fillText(FMT::format("{:16.16s}", pingData.host).c_str(), x, y);
      x += 238;
      if (pingData.pktLoss > 0) {
        p->setFillStyle("#FF0000");
        p->fillText(FMT::format("{:3d}", std::lround(pingData.pktLoss)).c_str(),
                    x, y);
      }
      x += 82;
      if (pingData.rttStats[0]) {
        p->setFillStyle("#006000");
        p->fillText(FMT::format("{:4.4g}", pingData.rttStats[0]/1000.0).c_str(),
                    x, y);
      }
      x += 102;
      if (pingData.rttStats[1]) {
        p->setFillStyle("#00AF00");
        p->fillText(FMT::format("{:4.4g}", pingData.rttStats[1]/1000.0).c_str(),
                    x, y);
      }
      x += 102;
      if (pingData.rttStats[2]) {
        p->setFillStyle("#00FF00");
        p->fillText(FMT::format("{:4.4g}", pingData.rttStats[2]/1000.0).c_str(),
                    x, y);
      }
      x += 102;
      if (pingData.rttStats[3]) {
        p->setFillStyle("#00AF00");
        p->fillText(FMT::format("{:4.4g}", pingData.rttStats[3]/1000.0).c_str(),
                    x, y);
      }
      x += 102;
      if (pingData.rttStats[4]) {
        p->setFillStyle("#006000");
        p->fillText(FMT::format("{:4.4g}", pingData.rttStats[4]/1000.0).c_str(),
                    x, y);
      }
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawStatsTable(QNanoPainter *p)
    {
      static int     scrollOffset = 0;
      static size_t  rotateIndex = 0;
      
      int  x = height() + 20;
      int  y = 40 - scrollOffset;
      auto  dataCopy = _data;
      std::rotate(dataCopy.begin(), dataCopy.begin() + rotateIndex,
                  dataCopy.end());
      for (size_t i = 0; i < dataCopy.size(); ++i) {
        if (y > (height() - _histoHeight)) {
          break;
        }
        DrawStatsTableRow(p, x, y, dataCopy[i]);
        y += 32;
      }
      // DrawStatsTableRow(p, x, y, dataCopy[0]);
      
      ++scrollOffset;
      if (scrollOffset > 32) {
        scrollOffset = 0;
        ++rotateIndex;
      }
      if (rotateIndex >= _data.size()) {
        rotateIndex = 0;
      }
      p->setFillStyle("#000000");
      p->fillRect(x, 0, width() - x, 20);
      p->fillRect(x, dataCopy.size() * 32 + 20, width() - x, 60);
      
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawHistogram(QNanoPainter *p)
    {
      const auto & histoData = _histogramData.Data();
      auto  maxBin = std::max_element(histoData.begin(), histoData.end(),
                                      [] (const auto & a, const auto & b)
                                      { return a.second < b.second; });
      uint32_t  maxValue = maxBin->second;
      int       histoWidth = (width() - (height() + 100));
      uint32_t  barWidth = histoWidth / histoData.size();
      QPointF   origin(height(), (height() * 7) / 10);
      _histoHeight = height() - (origin.y() + 38);
      
      p->moveTo(origin);
      p->setFillStyle("#000000");
      p->fillRect(origin.x(), origin.y(), (width() - (height() + 20)),
                  _histoHeight);
      QNanoColor  barStrokeColor(0,255,0,255);
      p->setStrokeStyle(barStrokeColor);
      QNanoColor  barFillColor(0,192,0,128);

      p->setTextBaseline(QNanoPainter::BASELINE_TOP);
      p->setTextAlign(QNanoPainter::QNanoPainter::ALIGN_CENTER);
      QNanoFont barLabelFont(QNanoFont::DEFAULT_FONT_NORMAL);
      barLabelFont.setPixelSize(barWidth / 1.75);
      p->setFont(barLabelFont);

      float  binX = 0;
      auto  binit = histoData.cbegin();
      auto  lastbin = histoData.cend();
      --lastbin;
      for ( ; binit != lastbin; ++binit) {
        int  barHeight = (binit->second * _histoHeight) / maxValue;
        if (barHeight > 0) {
          p->setFillStyle(barFillColor);
          p->fillRect(origin.x() + binX,
                      origin.y() + (_histoHeight - barHeight),
                      barWidth, barHeight);
          p->strokeRect(origin.x() + binX,
                        origin.y() + (_histoHeight - barHeight),
                        barWidth, barHeight);
        }
        p->setFillStyle(barStrokeColor);
        p->fillText(FMT::format("{:g}", binit->first/1000.0).c_str(),
                    origin.x() + binX + barWidth, //  / 2,
                    origin.y() + _histoHeight + 3);
        binX += barWidth;
      }
      int  barHeight = (binit->second * _histoHeight) / maxValue;
      if (barHeight > 0) {
        p->setFillStyle(QNanoColor(255,0,0,160));
        p->setStrokeStyle("#FF0000");
        p->fillRect(origin.x() + binX,
                    origin.y() + (_histoHeight - barHeight),
                    barWidth, barHeight);
        p->strokeRect(origin.x() + binX,
                      origin.y() + (_histoHeight - barHeight),
                      barWidth, barHeight);
      }
      binX += barWidth;

      //  scatter
      // p->setFillStyle(QNanoColor(0,192,255,128));
      QNanoLinearGradient scatterGrad(origin.x(), origin.y() - (_histoHeight * .2),
                                      origin.x(), origin.y() + _histoHeight,
                                      QNanoColor(128,128,255,160),
                                      QNanoColor(0,255,160,160));
      p->setFillStyle(scatterGrad);
      int  sampleWidth = barWidth; // histoWidth / 32;
      int  sampleX = (origin.x() + histoWidth - sampleWidth);
      auto  sit = _rttSamples.rbegin();
      for ( ; sit != _rttSamples.rend(); ++sit) {
        if (sampleX < origin.x()) {
          break;
        }
        for (const auto & rttSample : *sit) {
          float  sampleY = (origin.y() + _histoHeight);
          sampleY -= toLogScale(rttSample / 1000.0, _histoHeight, .25);
          p->fillRect(sampleX - 4, sampleY, sampleWidth - 4, 2);
        }
        sampleX -= sampleWidth;
      }
      if (sit != _rttSamples.rend()) {
        _rttSamples.pop_front();
      }
      
#if 0
      static int offset = 0;
      ++offset;
      if (offset >= 20) {
        offset = 0;
      }
      int  sampleX = (origin.x() + histoWidth + 20) - offset;
      auto  sit = _rttSamples.rbegin();
      for ( ; sit != _rttSamples.rend(); ++sit) {
        if (sampleX <= (origin.x() - 20)) {
          break;
        }
        for (const auto & rttSample : *sit) {
          float  sampleY = (origin.y() + _histoHeight);
          sampleY -= toLogScale(rttSample / 1000.0, _histoHeight, .25);
          p->fillRect(sampleX - 4, sampleY, 16, 2);
        }
        // sampleX -= 12;
        sampleX -= 20;
      }
      if (sit != _rttSamples.rend()
          && (_rttSamples.size() * 20) > (histoWidth + 20)) {
        _rttSamples.pop_front();
      }
#endif
      p->setFillStyle("#000000");
      //      p->fillRect(origin.x() - 20, origin.y(), 20, _histoHeight);
      p->fillRect(origin.x() + histoWidth, origin.y(), 50, _histoHeight);
      p->setTextAlign(QNanoPainter::ALIGN_LEFT);
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      p->setFillStyle(QNanoColor(0,192,255,192));
      p->fillText(".1", origin.x() + histoWidth + 4,
                  (origin.y() + _histoHeight) - toLogScale(0.1,_histoHeight,.25));
      p->fillText("1", origin.x() + histoWidth + 4,
                  (origin.y() + _histoHeight) - toLogScale(1,_histoHeight,.25));
      p->fillText("10", origin.x() + histoWidth + 4,
                  (origin.y() + _histoHeight) - toLogScale(10,_histoHeight,.25));
      p->fillText("100", origin.x() + histoWidth + 4,
                  (origin.y() + _histoHeight) - toLogScale(100,_histoHeight,.25));
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool PolarWindow::NodeInSecondHandPath(float angle, float width)
    {
      bool  rc = false;
      float  secHandNorm = (_secHandRad >= 0)
        ? _secHandRad : _secHandRad + (M_PI * 2.0);
      if (angle > (2 * M_PI)) {
        angle -= (2 * M_PI);
      }
      if (secHandNorm + (M_PI / 360.0) >= angle - width) {
        if (secHandNorm - (M_PI / 360.0) <= angle + width) {
          rc = true;
        }
      }
      return rc;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawOneNode(QNanoPainter *p, float size,
                                  float boxWidth, const PingStats & pingData,
                                  float angleRad)
    {
      float  percentile75 = toLogScale(pingData.rttStats[3] / 1000.0, size);
      float  percentile25 = toLogScale(pingData.rttStats[1] / 1000.0, size);

      if (pingData.pktLoss >= 0.1) {
        p->setStrokeStyle(QNanoColor(255,60,60,255));
        p->setFillStyle(QNanoColor(255,0,0,128));
        p->beginPath();
        p->moveTo(0, 0);
        p->arc(0, 0, toLogScale(pingData.pktLoss, size),
               boxWidth / 1.9, -boxWidth / 1.9, QNanoPainter::WINDING_CCW);
        p->closePath();
        p->fill();
        // p->stroke();
      }

      bool  highlight = NodeInSecondHandPath(angleRad, boxWidth / 1.9);
      int  labelX;
      if (pingData.pktLoss < 99) {
        if (highlight) {
          p->setStrokeStyle("#FFFFFF");
          p->setFillStyle("#8080FF");
        }
        else {
          p->setStrokeStyle("#00FF40");
          p->setFillStyle("#008020");
        }
        p->beginPath();
        p->arc(0, 0, toLogScale(pingData.rttStats[0] / 1000.0, size),
               -boxWidth / 1.9, 0, QNanoPainter::WINDING_CW);
        p->moveTo(toLogScale(pingData.rttStats[0] / 1000.0, size), 0);
        p->lineTo(toLogScale(pingData.rttStats[4] / 1000.0, size), 0);
        p->arc(0, 0, toLogScale(pingData.rttStats[4] / 1000.0, size),
               0, boxWidth / 1.9, QNanoPainter::WINDING_CW);
        p->stroke();
        
        p->beginPath();
        p->arc(0, 0, percentile25, boxWidth / 2, -boxWidth / 2,
               QNanoPainter::WINDING_CCW);
        p->arc(0, 0, percentile75, -boxWidth / 2, boxWidth / 2);
        p->closePath();
        p->fill();
        p->stroke();
        
        //  median arc
        p->beginPath();
        p->arc(0, 0, toLogScale(pingData.rttStats[2] / 1000.0, size),
               -boxWidth / 2, boxWidth / 2);
        p->setStrokeStyle("#00FF40");
        p->stroke();
        labelX = percentile75 + 4;
      }
      else {
        labelX = toLogScale(10, size) + 4;
      }
      
      //  label
      if (highlight) {
        p->setFillStyle("#80FFFF");
      }
      else {
        p->setFillStyle("#B0FFB0");
      }
      p->fillText(pingData.host.c_str(), labelX, -2);

      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::DrawNodes(QNanoPainter *p)
    {
      if (! _data.empty()) {
        float  size = std::min(width(), height());
        QPointF  center(height() / 2, height() / 2);
        
        p->translate(center.x(), center.y());
        float  angleRad = (_rotationDegrees * M_PI) / 180.0;
        p->rotate(angleRad);
        
        QNanoFont font3(QNanoFont::DEFAULT_FONT_NORMAL);
        float  fontSize = size / (_data.size() * 1.5);
        if (fontSize > 24) {
          fontSize = 24;
        }
        font3.setPixelSize(fontSize);
        
        p->setFont(font3);
        float  boxWidth = M_PI / (1.25 * _data.size());
        p->setTextBaseline(QNanoPainter::BASELINE_BOTTOM);
        p->setTextAlign(QNanoPainter::ALIGN_LEFT);
        for (const auto & node : _data) {
          DrawOneNode(p, size, boxWidth, node, angleRad);
          p->rotate((2 * M_PI) / _data.size());
          angleRad += (2 * M_PI) / _data.size();
        }
      }
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::RotateToNextNode()
    {
      double  degreesToMove = 360.0 / _data.size();
      while (degreesToMove >= 0.1) {
        IncrementRotation();
        degreesToMove -= 0.1;
        paintGL();
        // std::this_thread::sleep_for(std::chrono::milliseconds(50));
      }
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::IncrementRotation()
    {
      _rotationDegrees -= 0.15;
      if (_rotationDegrees < 0) {
        _rotationDegrees = 360;
      }
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::UpdateCoreTemp()
    {
#ifdef __linux__
      std::ifstream  is("/sys/class/thermal/thermal_zone0/temp");
      if (is) {
        uint32_t  millidegrees;
        if (is >> millidegrees) {
          _coreTemp = (float)millidegrees / 1000.0;
        }
      }
#endif
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::UpdateCPUUtil()
    {
      Rusage  r;
      TimeValue64  now(true);
      r.Get(RUSAGE_SELF);
      if (_rusage.MaxResidentSetSize()) {
        TimeValue64  procTime(r.UserTime());
        procTime += TimeValue64(r.SystemTime());
        procTime -= _rusage.UserTime();
        procTime -= _rusage.SystemTime();
        TimeValue64  elapsedTime(now);
        elapsedTime -= _rusageTime;
        _cpuUtil = ((double)procTime / (double)elapsedTime) * 100;
      }
      _rusage = r;
      _rusageTime = now;
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::UpdateOutPPS(uint64_t outpps)
    {
      _outpps = outpps;
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::keyPressEvent(QKeyEvent *ev)
    {
      if (Qt::Key_Q == ev->key()) {
        exit(0);
      }
      return;
    }
    
    
  }  // namespace Mcping

}  // namespace Dwm
