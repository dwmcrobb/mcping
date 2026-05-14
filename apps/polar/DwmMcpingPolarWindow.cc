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

#include <QImage>
#include <QPixmap>
#include <QScreen>

#include "DwmPortability.hh"
#include "DwmMcpingUIGlobals.hh"
#include "DwmMcpingCartesianPlotArea.hh"
#include "DwmMcpingPolarWindow.hh"
#include "DwmMcpingDilbert1.hh"
#include "qrcodegen.hh"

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

extern std::ofstream     g_debugstream;

namespace Dwm {

  namespace Mcping {

    static const QNanoColor  g_greenColor(0,255,0);
    static const QNanoColor  g_green160(0,255,0,160);
    static const QNanoColor  g_redColor(255,0,0);
    static const QNanoColor  g_red160(255,0,0,160);
    static const QNanoColor  g_blackColor(0,0,0);
    static const QNanoColor  g_whiteColor(255,255,255);

    static const std::string  sg_dayOfWeek[7] = {
      "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
    };
    static const std::string  sg_month[12] = {
      "Jan", "Feb", "Mar", "Apr", "May", "Jun",
      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };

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
    PolarWindow::PolarWindow()
        : QNanoWindow(QOpenGLWindow::NoPartialUpdate),
          _rotationDegrees(0.0), _senseFont(":fonts/FiraCode-Regular.ttf"),
          _tableFont(":fonts/FiraCode-Regular.ttf"),
          _currentTime(true), _coreTemp(0.0), _cpuUtil(0.0), _outpps(0),
          _inFlight(0), _showQrcode(false),
          _qrcode(qrcodegen::QrCode::encodeText("", qrcodegen::QrCode::Ecc::LOW)),
          _candlePlot(), _rttTable()
    {
      setFillColor("#000000");
      _tableFont.setPixelSize(32);
    }

    //------------------------------------------------------------------------
    //       width = (dRadius * 2) + (13 * lineWidth)
    //  and:
    //       dRadius = 1.5625 * lineWidth
    //  hence:
    //       width = (1.5625 * lineWidth * 2) + (13 * lineWidth)
    //       width = 16.125 * lineWidth
    //
    //       lineWidth = width / 16.125
    //       dRadius = 1.5625 * (width / 16.125)
    //       dRadius = width / 10.32
    //
    //  Also note that the height is:
    //   height = dRadius + lineWidth + (dRadius * 3.692307692307)
    //          = (width / 10.32) + (width / 16.125) + ((width / 10.32) * 3.692307692307)
    //          = (width / 10.32) + (width / 16.125) + (width / 2.795)
    //          = width * .516696481811
    //------------------------------------------------------------------------
    void DrawDwm(QNanoPainter *p, float xpos, float ypos, float width)
    {
      float  lineWidth = width / 16.125;
      float  dRadius = width / 10.32;
      float  wRadius = lineWidth;
      float  dStemLen = 3.692307692307 * dRadius;
        
      p->save();
      p->translate(xpos + lineWidth / 2, ypos - lineWidth / 2);
      
      p->setLineWidth(lineWidth);
      // p->setStrokeStyle(QNanoColor(170,103,0,255));
      p->setStrokeStyle(QNanoColor(0,128,0,255));
      p->setLineCap(QNanoPainter::CAP_ROUND);
      p->beginPath();
      //  draw 'd'
      float  x = dRadius;
      float  y = (-dRadius);
      p->arc(x, y, dRadius, 0, 2 * M_PI, QNanoPainter::WINDING_CCW);
      x += dRadius;
      p->lineTo(x, y - dStemLen);
      //  draw 'w'
      x += (lineWidth * 2);
      y = (-dRadius * 2);
      p->moveTo(x, y);
      p->lineTo(x, -wRadius);
      y = -wRadius;
      x += lineWidth;  // horiz center of first arch
      p->arc(x, y, lineWidth, M_PI, 2 * M_PI, QNanoPainter::WINDING_CCW);
      x += lineWidth;
      p->lineTo(x, -dRadius * 2);
      x += lineWidth;  // horiz center of second carch
      y = -wRadius;
      p->moveTo(x - lineWidth, -wRadius);
      p->arc(x, y, lineWidth, M_PI, 2 * M_PI, QNanoPainter::WINDING_CCW);
      x += lineWidth;
      p->lineTo(x, -dRadius * 2);

      //  draw 'm'
      x += (2 * lineWidth);
      p->moveTo(x, 0);
      y = (-2 * dRadius) + wRadius;
      p->lineTo(x, y);
      x += lineWidth;
      p->arc(x, y, lineWidth, M_PI, 0, QNanoPainter::WINDING_CW);
      x += lineWidth;
      p->lineTo(x, 0);
      y = (-2 * dRadius) + wRadius;
      p->moveTo(x, y);
      x += lineWidth;
      p->arc(x, y, lineWidth, M_PI, 0, QNanoPainter::WINDING_CW);
      x += lineWidth;
      p->lineTo(x, 0);

      p->stroke();
      p->setLineCap(QNanoPainter::CAP_BUTT);
      p->restore();
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::paint(QNanoPainter *p)
    {
      static  float prevWidth = 0;
      if (prevWidth != width()) {
        g_debugstream << "prevWidth: " << prevWidth;
        prevWidth = width();
        g_debugstream << " width(): " << prevWidth << '\n' << std::flush;
      }
      float  size = std::min(width(), height());
      QPointF  center(height() / 2, height() / 2);

      p->setFillStyle(g_blackColor);
      p->fillRect(0, 0, width(), height());
      PaintRttGrid(p, size, center);
      // PaintPktLossGrid(p, size, center);

      _mcroverAlerts.Draw(p, height(), 0, width() - height(), height() / 3);
      _weatherConditions.Draw(p, height() + (width() - height()) / 2,
                              _mcroverAlerts.DrawnHeight() + 15,
                              (width() - height()) / 2, 128);
      _dailyForecasts.Draw(p, height() + (width() - height()) / 2,
                           _mcroverAlerts.DrawnHeight() + 15
                           + _weatherConditions.DrawnHeight() + 15,
                           (width() - height()) / 2,
                           (height() * .67)
                           - (_mcroverAlerts.DrawnHeight() +
                              _weatherConditions.DrawnHeight() + 30));
      _hourlyForecasts.Draw(p, height() + (width() - height()) / 2,
                            height() * .67,
                            (width() - height()) / 2,
                            height() * .33);
      
      if (! _data.empty()) {
        QNanoFont font(QNanoFont::DEFAULT_FONT_BOLD);
        font.setPixelSize(32);
        p->setFont(font);
        _rttTable.Draw(p, height(), _mcroverAlerts.DrawnHeight() + 16,
                       (width() - height()) / 2,
                       height() - (_mcroverAlerts.DrawnHeight() + 
                                   .33 * height() + 16),
                       _data);
        DrawHistogram(p);
      }
      DrawNodes(p);
      DrawInFlight(p, size);
      DrawQRCode(p, size);
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::PaintRttGrid(QNanoPainter *p, float size,
                                   const QPointF & center)
    {
      DrawClock(p, size, center);
      p->setLineWidth(2);
      p->setStrokeStyle("#006000");
      p->setFillStyle("#006000");
      p->beginPath();
      for (int i = 0; i < 4; ++i) {
        p->circle(center, size * (i+1) * .12);
      }
      p->stroke();
      QNanoFont font(QNanoFont::DEFAULT_FONT_BOLD);
      font.setPixelSize(20);
      p->setFont(font);
      p->fillText("0.1", center.x(), center.y() + (size * .12 * -1) - 2);
      p->fillText("1",   center.x(), center.y() + (size * .24 * -1) - 2);
      p->fillText("10",  center.x(), center.y() + (size * .36 * -1) - 2);
      p->fillText("100", center.x(), center.y() + (size * .48 * -1) - 2);
      return;
    }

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
    void PolarWindow::DrawSecondHand(QNanoPainter *p,
                                     float size, const QPointF & center,
                                     const struct tm & tms)
    {
      TimeValue64  now(true);
      if (now > _currentTime) {
        _currentTime = now;
      }
      TimeValue  handsecs(_currentTime.Secs() % 60, _currentTime.Usecs());
      float secDeg = ((double)(handsecs) * 6) - 90;
      _secHandRad = (secDeg * M_PI) / 180.0;

      p->save();
      p->translate(center.x(), center.y());
      p->rotate(_secHandRad);
      QNanoLinearGradient  gradient(0, size * -0.12, size * 0.48, 0,
                                    QNanoColor(0,0,0,0),
                                    QNanoColor(0,255,0,128));
      p->setFillStyle(gradient);
      p->beginPath();
      p->arc(0, 0, toLogScale(100, size), - M_PI/2.0, 0);
      p->arc(0, 0, toLogScale(0.02, size), 0, -M_PI/2,
             QNanoPainter::WINDING_CCW);
      // p->lineTo(0, 0);
      p->closePath();
      p->fill();

      p->setFillStyle(g_greenColor);
      p->beginPath();
      p->moveTo(size *.46, size *.012);
      p->lineTo(size *.46, size * -.012);
      p->lineTo(size * .48, 0);
      p->closePath();
      p->fill();

      p->restore();
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::DrawMinuteHand(QNanoPainter *p,
                                     float size, const QPointF & center,
                                     const struct tm & tms)
    {
      QNanoRadialGradient  gradient(center.x(), center.y(), size*0.5);
      gradient.setStartColor(QNanoColor(0,255,0,96));
      gradient.setEndColor(QNanoColor(0,255,0,160));
      p->setFillStyle(gradient);
      p->setStrokeStyle("#00FF00");
      p->setLineWidth(1);
      float  minDeg = (tms.tm_min * 6) + (tms.tm_sec * 0.1) - 90;
      float  minRad = (minDeg * M_PI) / 180.0;

      p->save();
      p->translate(center.x(), center.y());
      p->rotate(minRad);
      p->beginPath();
      p->arc((size * .47) - 2, 0, size * .01, -M_PI_2, M_PI_2);
      p->arc(0, 0, toLogScale(0.02, size),
             M_PI_2, -M_PI_2, QNanoPainter::WINDING_CW);
      p->closePath();
      p->fill();
      p->stroke();
      p->restore();
      
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::DrawHourHand(QNanoPainter *p,
                                   float size, const QPointF & center,
                                   const struct tm & tms)
    {
      QNanoRadialGradient  gradient(center.x(), center.y(), size * 0.25);
      // gradient.setStartColor(QNanoColor(0,96,192,160));
      // gradient.setEndColor(QNanoColor(0,96,192,255));
      gradient.setStartColor(QNanoColor(0,255,0,96));
      gradient.setEndColor(QNanoColor(0,255,0,160));
      p->setFillStyle(gradient);
      float  hourDeg = ((tms.tm_hour % 12) * 30.0) + (tms.tm_min * 0.5);
      hourDeg -= 90;
      float  hourRad = (hourDeg * M_PI) / 180.0;
      // p->setStrokeStyle("#0090FF");
      p->setStrokeStyle("#00FF00");
      p->setLineWidth(1);

      p->save();
      p->translate(center.x(), center.y());
      p->rotate(hourRad);
      p->beginPath();
      p->arc(toLogScale(2.0, size), 0, size / 100, - M_PI_2, M_PI_2);
      p->arc(0, 0, toLogScale(0.02, size), M_PI_2, -M_PI_2);
      p->closePath();
      p->fill();
      p->stroke();
      p->restore();
      
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::DrawClockTickMarks(QNanoPainter *p, float size,
                                         const QPointF & center)
    {
      p->save();
      p->setStrokeStyle("#006000");
      p->translate(center.x(), center.y());
      p->setLineWidth(8);
      p->beginPath();
      for (int i = 0; i < 360; i += 30) {
        p->moveTo(toLogScale(70, size), 0);
        p->lineTo(toLogScale(100, size), 0);
        p->rotate(M_PI / 6.0);
      }
      p->stroke();

      p->setLineWidth(2);
      p->beginPath();
      for (int i = 0; i < 360; i += 6) {
        if (i % 30) {
          p->moveTo(toLogScale(80, size), 0);
          p->lineTo(toLogScale(100, size), 0);
        }
        p->rotate(M_PI / 30.0);
      }
      p->stroke();
      p->restore();
      return;
    }

    //------------------------------------------------------------------------
    //  width = m_width + lineWidth + c_width + lineWidth + p_width
    //          + lineWidth + i_width + lineWidth + n_width
    //          + lineWidth + g_width
    //  m_width = 5 * lineWidth
    //  c_width = 4.125 * lineWidth
    //  p_width = 4.125 * lineWidth
    //  i_width = lineWidth
    //  n_width = ???
    //------------------------------------------------------------------------
    void DrawMcping(QNanoPainter *p, float xpos, float ypos, float width)
    {
      float  lineWidth = width / 16.125;
      float  pRadius = width / 10.32;
      float  mRadius = lineWidth;
      float  nRadius = (pRadius * 4.5) / 5;
      float  pStemLen = 3.0 * pRadius;
      float  gStemLen = pStemLen - nRadius;
      
      p->save();
      p->translate(xpos + lineWidth / 2,
                   ypos + (1.5 * lineWidth) - (lineWidth / 2) - (pStemLen - pRadius));
      p->setLineWidth(lineWidth);

      static float  gx = 0;
      float  gy = -pRadius;
      QNanoRadialGradient  gradient(gx, gy, pRadius + (lineWidth / 2));
      gradient.setStartColor(QNanoColor(224,255,224,255));
      gradient.setEndColor(QNanoColor(0,128,0,255));
      gx += width / (PAINTS_PER_SECOND * 2);
      if (gx > (width * 2)) {
        gx = 0;
      }
      p->setStrokeStyle(gradient);
      p->setLineCap(QNanoPainter::CAP_ROUND);

      p->beginPath();
      //  draw 'm'
      float  x = (2 * lineWidth);
      p->moveTo(x, 0);
      float  y = (-2 * pRadius) + mRadius;
      p->lineTo(x, y);
      x += lineWidth;
      p->arc(x, y, lineWidth, M_PI, 0, QNanoPainter::WINDING_CW);
      x += lineWidth;
      p->lineTo(x, 0);
      y = (-2 * pRadius) + mRadius;
      p->moveTo(x, y);
      x += lineWidth;
      p->arc(x, y, lineWidth, M_PI, 0, QNanoPainter::WINDING_CW);
      x += lineWidth;
      p->lineTo(x, 0);

      //  draw 'c'
      x += (lineWidth * 2) + pRadius;
      y = -pRadius;
      float  incr = pRadius * sin(M_PI/4);
      p->moveTo(x + incr, y + incr);
      p->arc(x, y, pRadius, M_PI/4, -M_PI/4, QNanoPainter::WINDING_CW);

      //  draw 'p'
      x += (lineWidth * 3);
      y = -pRadius;
      p->moveTo(x, y);
      p->arc(x + pRadius, y, pRadius, -M_PI, M_PI, QNanoPainter::WINDING_CCW);
      p->lineTo(x, y + pStemLen);

      //  draw 'i'
      x += (pRadius * 2) + (2 * lineWidth);
      y = -2 * pRadius;
      p->moveTo(x, 0);
      p->lineTo(x, y);
      p->stroke();

      p->setLineWidth(lineWidth - 2);
      p->beginPath();
      y -= 1.5 * lineWidth;
      p->moveTo(x, y);
      p->circle(x, y, 1);
      p->stroke();
      
      p->setLineWidth(lineWidth);
      p->beginPath();

      //  draw 'n'
      x += 2 * lineWidth;
      y = (-2 * pRadius) + nRadius;
      p->moveTo(x, 0);
      p->lineTo(x, y);
      p->arc(x + nRadius, y, nRadius, -M_PI, 0, QNanoPainter::WINDING_CW);
      x += (2 * nRadius);
      p->lineTo(x, 0);

      //  draw 'g'
      x += (2 * lineWidth) + (pRadius * 2);
      y = -pRadius;
      p->moveTo(x, y);
      p->arc(x - pRadius, y, pRadius, 0, 2* M_PI, QNanoPainter::WINDING_CW);
      y += gStemLen;
      p->lineTo(x, y);
      p->arc(x - nRadius, y, nRadius, 0, M_PI, QNanoPainter::WINDING_CW);
      
      p->stroke();
      p->setLineCap(QNanoPainter::CAP_BUTT);
      p->restore();
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::SetQRCode(const std::string & s)
    {
      using qrcodegen::QrCode;
      _qrcode = QrCode::encodeText(s.c_str(), QrCode::Ecc::LOW);
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::DrawQRCode(QNanoPainter *p, float size)
    {
      if (_showQrcode && (_qrcode.getSize() > 0)) {
        float  qrSize = size / 8;
        int    cellSize = (qrSize / (_qrcode.getSize() + 4));
        p->save();
        p->translate(0, size - qrSize);
        p->setFillStyle(g_blackColor);
        p->fillRect(0, 0, qrSize, qrSize);
        p->beginPath();
        for (int y = -2; y < _qrcode.getSize() + 2; ++y) {
          for (int x = -2; x < _qrcode.getSize() + 2; ++x) {
            if (! _qrcode.getModule(x, y)) {
              p->rect((x+4) * cellSize, (y+4) * cellSize, cellSize, cellSize);
            }
          }
        }
        p->setFillStyle(g_whiteColor);
        p->fill();
        p->restore();
      }
      return;
    }

    //------------------------------------------------------------------------
    static float TextWidth(QNanoPainter *p, const QString & text) 
    {
      static const QString  space("n");
      if (" " == text) {
        return p->textBoundingBox(space, 0, 0).width();
      }
      return p->textBoundingBox(text, 0, 0).width();
    }

    //------------------------------------------------------------------------
    static float TextArcAngle(QNanoPainter *p, const QString & text,
                              float radius)
    {
      return asin((TextWidth(p, text)) / radius);
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::DrawDateTimeText(QNanoPainter *p, float size,
                                       const QPointF & center,
                                       const struct tm & tm)
    {
      int    fontSize = size / 20;
      float  offset = fontSize / 2.0;
      // QNanoFont font(_senseFont);
      QNanoFont font(QNanoFont::DEFAULT_FONT_NORMAL);
      font.setPixelSize(fontSize);
      p->setFont(font);
      p->setTextAlign(QNanoPainter::QNanoPainter::ALIGN_CENTER);

      std::string  timestr =
        FMT::format("{:2d}:{:02d}:{:02d}", tm.tm_hour, tm.tm_min, tm.tm_sec);
      p->save();
      p->translate(size / 2, size / 2);
      p->rotate(-0.31 * M_PI);
      p->setFillStyle("#A0FFA0");
      for (int i = 0; i < timestr.size(); ++i) {
        p->fillText(QString(timestr[i]), 0, (-size / 2) - offset);
        p->rotate(M_PI / 60);
      }
      p->restore();
      
      offset += fontSize;
      font.setPixelSize(fontSize * .75);
      p->setFont(font);
      std::string  datestr =
        FMT::format("{} {:02d}", sg_month[tm.tm_mon % 12], tm.tm_mday);
      p->save();
      p->translate(size / 2, size / 2);
      p->rotate(-0.28 * M_PI);
      p->setFillStyle("#30FF30");
      float  txtRadius = (size / 2) + (offset * 1.05);
      for (int i = 0; i < datestr.size(); ++i) {
        QString  tmpstr(datestr[i]);
        p->fillText(tmpstr, 0, -txtRadius);
        p->rotate(TextArcAngle(p, tmpstr, txtRadius) * 1.1);
      }
      p->restore();
      
      offset += fontSize * .8;
      fontSize *= .75;
      font.setPixelSize(fontSize * .75);
      p->setFont(font);
      std::string  daystr = sg_dayOfWeek[tm.tm_wday % 7];
      p->save();
      p->translate(size / 2, size / 2);
      p->rotate(-0.265 * M_PI);
      p->setFillStyle("#30FF30");
      p->setTextAlign(QNanoPainter::ALIGN_LEFT);
      for (int i = 0; i < daystr.size(); ++i) {
        QString  tmpstr(daystr[i]);
        p->fillText(tmpstr, 0, (-size / 2) - offset);
        p->rotate(TextArcAngle(p, tmpstr, (size / 2) + offset) * 1.1);
      }
      p->restore();

      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::DrawClockDigits(QNanoPainter *p, float size,
                                      const QPointF & center)
    {
      p->save();
      // QNanoFont font(_senseFont);
      QNanoFont font(QNanoFont::DEFAULT_FONT_NORMAL);
      font.setPixelSize(size * .08);
      p->setFont(font);
      p->setFillStyle("#004000");
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      p->setTextAlign(QNanoPainter::QNanoPainter::ALIGN_CENTER);
      p->translate(center);
      p->fillText("3", size * .43, 0);

      float  x = cos(M_PI/6.0) * (size * .43);
      float  y = sin(M_PI/6.0) * (size * .43);
      p->fillText("4", x, y);
      x = cos(M_PI/3.0) * (size * .43);
      y = sin(M_PI/3.0) * (size * .43);
      p->fillText("5", x, y);
      x = 0;
      y = (size * .43);
      p->fillText("6", x, y);
      x = cos((M_PI * 2) / 3) * (size * .43);
      y = sin((M_PI * 2) / 3) * (size * .43);
      p->fillText("7", x, y);
      x = cos((M_PI * 5) / 6) * (size * .43);
      y = sin((M_PI * 5) / 6) * (size * .43);
      p->fillText("8", x, y);
      x = size * -.43;
      y = 0;
      p->fillText("9", x, y);
      x = cos(M_PI/6.0) * (size * -.41);
      y = sin(M_PI/6.0) * (size * -.41);
      p->fillText("10", x, y);
      x = cos(M_PI/3.0) * (size * -.41);
      y = sin(M_PI/3.0) * (size * -.41);
      p->fillText("11", x, y);
      x = 0;
      y = (size * -.42);
      p->fillText("12", x, y);
      x = cos(M_PI/3.0) * (size * .42);
      y = sin(M_PI/3.0) * (size * -.42);
      p->fillText("1", x, y);
      x = cos(M_PI/6.0) * (size * .43);
      y = sin(M_PI/6.0) * (size * -.43);
      p->fillText("2", x, y);
      p->restore();
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::DrawClock(QNanoPainter *p, float size,
                                const QPointF & center)
    {
      time_t  now = time((time_t *)0);
      struct tm  tm;
      localtime_r(&now, &tm);
      p->setFillStyle("#60FF60");
      DrawDateTimeText(p, size, center, tm);
      
      DrawDwm(p, size * .87, size * .99, size/12);
      DrawMcping(p, size * .82, (size / 12) * .516696481811, size/12);
      p->setLineWidth(4);
      DrawClockTickMarks(p, size, center);
      DrawClockDigits(p, size, center);
      DrawMinuteHand(p, size, center, tm);
      DrawHourHand(p, size, center, tm);
      DrawSecondHand(p, size, center, tm);
      // _binaryClock.paint(p, size, tm);

      _senseFont.setPixelSize(size / 37.5);
      p->setFont(_senseFont);
      DrawCPUUtil(p, size, _senseFont);
      DrawOutputPPS(p, size);
      DrawInterfaceStatus(p, size);
#ifdef __linux__
      DrawCoreTemp(p, size);
#endif
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::DrawCPUUtil(QNanoPainter *p, float size,
                                  QNanoFont & font)
    {
      if (0 == _cpuUtil)
        return;

      QNanoLinearGradient  strokeGrad(size * .5, size, size, size / 2,
                                      QNanoColor(0,224,255,192), g_colorRed);
      p->setStrokeStyle(strokeGrad);
      float  fontSize = (size * .015) + 4;
      p->setLineWidth(fontSize);
      p->setLineCap(QNanoPainter::CAP_ROUND);

      float  cpuAngle = (_cpuUtil / 100.0) * (M_PI / 2);
      if (cpuAngle > (M_PI / 180.0)) {
        p->beginPath();
        p->arc(size / 2, size / 2, (size * .5) - (fontSize / 2),
               (M_PI / 2) - cpuAngle, 
               (M_PI	/ 2) - (M_PI / 180.0),
               QNanoPainter::WINDING_CW);
      }
      p->stroke();
      p->setLineWidth(2);

      p->save();
      p->setFillStyle(g_colorWhite);
      p->translate(size / 2, size / 2);
      float  incr = (M_PI / 120);
      std::string  s = FMT::format(" cpu {:3.1f}%", _cpuUtil);
      float  labelAngle = (s.size()) * incr;
      if (cpuAngle > labelAngle) {
        p->rotate(-cpuAngle + labelAngle);
      }
      else {
        p->rotate(-cpuAngle - incr);
      }
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      p->setTextAlign(QNanoPainter::QNanoPainter::ALIGN_LEFT);
      font.setPixelSize(fontSize - 2);
      p->setFont(font);
      for (int i = 0; i < s.size(); ++i) {
        p->fillText(QString(s[i]), 0, (size * .5) - (fontSize / 2));
        p->rotate(-incr);
      }
      p->restore();
      
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::DrawOutputPPS(QNanoPainter *p, float size)
    {
      if (0 == _outpps) return;
      
      static QNanoColor  outPpsColor(32,255,144,255);
      p->setFillStyle(outPpsColor);
      p->setStrokeStyle(outPpsColor);
      float  fontSize = (size * .015) + 4;
      p->setLineWidth(fontSize);
      p->setLineCap(QNanoPainter::CAP_ROUND);
      float  barAngle = (_outpps * M_PI) / 180;
      p->beginPath();
      p->arc(size / 2, size / 2, (size * .5) - (fontSize / 2),
             (M_PI / 2) + (M_PI / 180),
             (M_PI / 2) + barAngle, QNanoPainter::WINDING_CW);
      p->stroke();
      p->setLineWidth(2);

      p->save();
      p->translate(size / 2, size / 2);
      float  incr = (M_PI / 120);
      std::string  s = FMT::format("{:3d} pps", _outpps);
      float  labelAngle = (s.size() + 1) * incr;
      if (barAngle > labelAngle) {
        p->rotate(barAngle);
        p->setFillStyle(g_colorBlack);
      }
      else {
        p->rotate(barAngle + labelAngle);
        p->setFillStyle(outPpsColor);
      }
      // p->rotate(M_PI / 4);
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      QNanoFont  font(g_fontFiraRegular);
      font.setPixelSize(fontSize - 2);
      p->setFont(font);
      for (int i = 0; i < s.size(); ++i) {
        p->fillText(QString(s[i]), 0, (size * .5) - (fontSize / 2));
        p->rotate(-incr);
      }
      p->restore();
      
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::DrawInFlight(QNanoPainter *p, float size)
    {
      static QNanoColor  outPpsColor(32,255,144,255);
      QNanoLinearGradient  grad(0, size * .5, size * .5, size,
                                g_redColor, QNanoColor(0,255,0,176));
      p->setFillStyle(grad);
      p->setStrokeStyle(grad);
      
      if (_inFlight > 1) {
        p->setLineWidth((size * .015) + 4);
        p->setLineCap(QNanoPainter::CAP_ROUND);
        float  barAngle = (_inFlight / (_data.size() * 4.0)) * M_PI_2;
        p->beginPath();
        p->arc(size / 2, size / 2, (size * .470) + 2,
               M_PI_2 + (M_PI / 180),
               M_PI_2 + barAngle, QNanoPainter::WINDING_CW);
        p->stroke();

        p->setLineWidth(2);

        p->save();
        p->translate(size / 2, size / 2);
        float  incr = (M_PI / 120);
        p->setFillStyle(g_colorWhite);
        std::string  s = FMT::format("{:3d} in flight", _inFlight);
        float  labelAngle = (s.size() + 2) * incr;
        if (labelAngle > barAngle) {
          p->rotate(labelAngle + barAngle);
        }
        else {
          p->rotate(barAngle);
        }
        for (int i = 0; i < s.size(); ++i) {
          p->fillText(QString(s[i]), 0, (size * .472)/* + (size / 37.5) */);
          p->rotate(-incr);
        }
        p->restore();
      }
      
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::DrawCoreTemp(QNanoPainter *p, float size)
    {
      QNanoLinearGradient  radtempgrad(size * .5, 0, size, size / 2,
                                       QNanoColor(0,255,255,192), g_redColor);
      p->setStrokeStyle(radtempgrad);
      float  fontSize = (size * .015) + 4;
      p->setLineWidth(fontSize);
      p->setLineCap(QNanoPainter::CAP_ROUND);
      float  barAngle = (_coreTemp * M_PI) / 180;
      p->beginPath();
      p->arc(size / 2, size / 2, (size * .5) - (fontSize / 2), -M_PI / 2,
             (-M_PI / 2) + barAngle, QNanoPainter::WINDING_CW);
      p->stroke();
      p->setLineWidth(2);
      p->setLineCap(QNanoPainter::CAP_BUTT);

      p->save();
      p->setFillStyle(g_colorWhite);
      p->translate(size / 2, size / 2);
      float  incr = (M_PI / 120);
      std::string  s = FMT::format("core {:3.1f}", _coreTemp);
      float  labelAngle = (s.size() + 2) * incr;
      if (barAngle > labelAngle) {
        p->rotate(barAngle - labelAngle);
      }
      else {
        p->rotate(barAngle);
      }
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      p->setTextAlign(QNanoPainter::QNanoPainter::ALIGN_LEFT);
      QNanoFont  font(g_fontFiraRegular);
      font.setPixelSize(fontSize - 2);
      p->setFont(font);
      QString  qs = QString::fromUtf8(s.c_str());
      float  textRadius = (size * (-.5)) + (fontSize / 2);
      for (int i = 0; i < qs.size(); ++i) {
        p->fillText(QString(qs[i]), 0, textRadius);
        p->rotate(incr);
      }
      p->fillText("\xc2\xb0", 0, textRadius);
      p->rotate(incr);
      p->fillText("C", 0, textRadius);
      
      p->restore();
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::DrawInterfaceStatus(QNanoPainter *p, float size)
    {
      p->save();
      p->translate(size / 2, size / 2);
      p->rotate((-.4) * M_PI);
      float  incr = (M_PI / 90);
      for (const auto & intf : _intfs) {
        if (intf.second.IsUp()
            && (intf.second.Addr() != Ipv4Address("127.0.0.1"))) {
          p->setFillStyle(intf.second.IsRunning() ? g_greenColor : g_redColor);
          for (char c : intf.second.Name()) {
            p->fillText(QString(c), 0, size * (-.49));
            p->rotate(incr);
          }
          p->rotate(incr);
        }
      }
      p->restore();
      return;
    }

#if 0
    //------------------------------------------------------------------------
    void PolarWindow::DrawStatsTableRow(QNanoPainter *p, int x, int y,
                                        float fontSize,
                                        const PingStats & pingData)
    {
      static const QNanoColor  fillStyles[3] = {
        QNanoColor(0xB0, 0xFF, 0xB0, 0xFF),
        QNanoColor(0x00, 0xA0, 0x00, 0xFF),
        QNanoColor(0x00, 0xDF, 0x00, 0xFF)
      };
      
      p->setFillStyle(fillStyles[0]);
      p->fillText(FMT::format("{:>16.16s}                   {:5.4}",
                              pingData.host,
                              pingData.rttStats[2]/1000.0).c_str(), x, y);
      p->setFillStyle(fillStyles[1]);
      p->fillText(FMT::format("                     {:5.4}                       {:5.4}",
                              pingData.rttStats[0]/1000.0,
                              pingData.rttStats[4]/1000.0).c_str(), x, y);
      p->setFillStyle(fillStyles[2]);
      p->fillText(FMT::format("                            {:5.4}         {:5.4}",
                              pingData.rttStats[1]/1000.0,
                              pingData.rttStats[3]/1000.0).c_str(), x, y);
      if (pingData.pktLoss > 0.0) {
        p->setFillStyle(g_colorRed);
        p->fillText(FMT::format("                 {:3}",
                                (uint64_t)(pingData.pktLoss)).c_str(),
                    x, y);
      }
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::DrawStatsTable(QNanoPainter *p, float origX,
                                     float origY, float width, float height)
    {
      static const QNanoColor  bgColors[3] = {
        QNanoColor(0,0,0,255),
        QNanoColor(0,72,10,255),
        QNanoColor(0,96,0,255)
      };

      static bool    needScrolling = false;
      static int     scrollOffset = 0;
      static size_t  rotateIndex = 0;
      static uint8_t  bgIndex = 0;
      static const QString  titleStr("round trips (ms)");
      static const std::string  columnLabels =
        FMT::format("{:>16.16s}       {:6.6s}{:5.5s}{:6.6s}   {:6.6s} {:6.6s}",
                    "target", "min", "25th", "median", "75th", "95th");
      static const QString  columnStr(columnLabels.c_str());
      
      QNanoFont  font(_tableFont);
      float  fontSize = width / ((columnLabels.size() + 3) * FIRA_FONT_RATIO);
      if (fontSize > 32)       { fontSize = 32; }
      else if (fontSize < 12)  { fontSize = 12; }

      font.setPixelSize(fontSize);
      p->setFont(font);

      p->save();
      p->translate(origX, origY);
      int  x = (fontSize * FIRA_FONT_RATIO) / 2;
      int  y = ((fontSize * 2) + 4) - scrollOffset;
      auto  dataCopy = _data;
      if ((dataCopy.size() + 1) * (fontSize + 4) > height) {
        needScrolling = true;
      }
      else {
        scrollOffset = 0;
        needScrolling = false;
      }
      std::rotate(dataCopy.begin(), dataCopy.begin() + rotateIndex,
                  dataCopy.end());
      p->setTextBaseline(QNanoPainter::BASELINE_TOP);
      p->setTextAlign(QNanoPainter::QNanoPainter::ALIGN_LEFT);
      size_t  di = 0;
      for ( ; di < dataCopy.size(); ++di) {
        if ((y - 2) > height + scrollOffset + 4) {
          break;
        }
        DrawStatsTableRow(p, x, y, fontSize, dataCopy[di]);
        y += fontSize + 4;
      }

      if (needScrolling) {
        DrawStatsTableRow(p, x, y+4, fontSize, dataCopy[0]);
        y += fontSize + 4;
        scrollOffset += (((fontSize + 4) / PAINTS_PER_SECOND) + 0.5);
      }
      
      if (scrollOffset > fontSize + 4) {
        scrollOffset = 0;
        ++rotateIndex;
        bgIndex = rotateIndex & 0xFF;
      }
      if (rotateIndex >= _data.size()) {
        rotateIndex = 0;
      }
      p->setFillStyle("#000000");
      // p->fillRect(0, 0, width, (fontSize * 2) + 4);

      auto  titleBounds = p->textBoundingBox(titleStr, x, 2);
      auto  columnBounds = p->textBoundingBox(columnStr, x, 2);
      float  charWidth = fontSize * FIRA_FONT_RATIO;
      p->setFillStyle(bgColors[1]);
      p->setStrokeStyle(bgColors[1]);
      p->beginPath();
      p->moveTo(0, (fontSize * 2) + 4);
      p->lineTo(0, (fontSize + 4) / 3);
      p->arcTo(0, 0, (fontSize + 4) / 3, 0, (fontSize + 4) / 3);
      float  arcRadius = (fontSize) / 2;
      p->lineTo(titleBounds.width() + charWidth/2, 0);
      p->arcTo(titleBounds.width() + charWidth/2 + arcRadius, 0,
               titleBounds.width() + charWidth/2 + arcRadius, arcRadius,
               arcRadius);
      p->arcTo(titleBounds.width() + charWidth/2 + arcRadius,
               fontSize,
               titleBounds.width() + charWidth/2 + arcRadius * 2,
               fontSize,
               arcRadius);
      p->lineTo(columnBounds.width() + charWidth / 2 - arcRadius,
                fontSize);
      p->arcTo(columnBounds.width() + charWidth / 2, fontSize,
               columnBounds.width() + charWidth / 2, fontSize + arcRadius,
               arcRadius);
      p->lineTo(columnBounds.width() + charWidth / 2, (fontSize * 2) + 4);
      p->closePath();
      p->fill();
      p->stroke();
      
      p->beginPath();
      p->moveTo(0, (fontSize * 2) + 4);
      p->lineTo(columnBounds.width() + charWidth / 2, (fontSize * 2) + 4);
      p->lineTo(columnBounds.width() + charWidth / 2, height - (arcRadius+1));
      p->arcTo(columnBounds.width() + charWidth / 2, height - 1,
               columnBounds.width() + charWidth / 2 - arcRadius, height-1,
               arcRadius);
      p->lineTo(arcRadius, height-1);
      p->arcTo(0, height-1,
               0, height - (arcRadius+1), arcRadius);
      p->closePath();
      p->stroke();

      std::string  numTargetsStr = FMT::format("{}", dataCopy.size());
      float  numTargetsWidth = charWidth * (numTargetsStr.size() + 1);
      
      p->beginPath();
      float  startx = titleBounds.width() + charWidth/2;
      p->moveTo(startx, 0);
      p->lineTo(startx + arcRadius + numTargetsWidth, 0);
      p->arcTo(startx + arcRadius + numTargetsWidth + arcRadius,
               0,
               startx + arcRadius + numTargetsWidth + arcRadius,
               arcRadius,
               arcRadius);
      p->arcTo(startx + arcRadius + numTargetsWidth + arcRadius,
               arcRadius * 2,
               startx + arcRadius + numTargetsWidth
               + (arcRadius * 2), arcRadius * 2, arcRadius);
      p->lineTo(startx + arcRadius * 2, arcRadius * 2);
      p->arcTo(startx + arcRadius, arcRadius * 2,
               startx + arcRadius, arcRadius, arcRadius);
      p->arcTo(startx + arcRadius, 0, startx, 0, arcRadius);
      p->closePath();
      p->setFillStyle(g_greenColor);
      p->fill();
      p->stroke();
      
      p->beginPath();
      p->moveTo(0, (fontSize * 2) + 4);
      p->lineTo(columnBounds.width() + charWidth / 2, (fontSize * 2) + 4);
      p->setStrokeStyle(g_greenColor);
      p->stroke();
      
      p->setFillStyle(g_greenColor);
      p->fillText(columnStr, x, fontSize + 4);
      p->setFillStyle(g_colorLightGreen);
      p->fillText(titleStr, x, 2);

      p->setFillStyle(QNanoColor(0,0,0));
      QNanoFont  numAlertsFont(g_fontFiraBold);
      numAlertsFont.setPixelSize(fontSize);
      p->setFont(numAlertsFont);
      p->fillText(numTargetsStr.c_str(), startx + arcRadius * 2, 2);
      
      p->restore();
      return;
    }
#endif

    //------------------------------------------------------------------------
    void PolarWindow::DrawHistogram(QNanoPainter *p)
    {
      const auto & histoData = _histogramData.Data();
      auto  maxBin = std::max_element(histoData.begin(), histoData.end(),
                                      [] (const auto & a, const auto & b)
                                      { return a.second < b.second; });
      uint32_t  maxValue = maxBin->second;
      CartesianPlotArea  cpArea(height(), (height() * 67) / 100,
                                (width() - height()) / 2.0,
                                (height() * 33) / 100);
      QRectF    plotArea = cpArea.plotArea();
      uint32_t  barWidth = plotArea.width() / histoData.size();
      QPointF   origin(cpArea.area().x(), cpArea.area().y());

      p->setFillStyle(g_blackColor);
      p->fillRect(cpArea.area());
      
#if 0
      p->setFillStyle(QNanoColor(255,255,0,128));
      p->fillRect(cpArea.area());
      p->setFillStyle(QNanoColor(255,0,255,128));
      p->fillRect(plotArea);
      p->setFillStyle(QNanoColor(0,255,255,128));
      p->fillRect(cpArea.yaxis2LabelArea());
      p->setFillStyle(QNanoColor(0,60,255,128));
      p->fillRect(cpArea.xaxisLabelArea());
#endif 
      _candlePlot.drawCandles(p, plotArea.x(), plotArea.y(),
                              plotArea.height(), plotArea.width());
      
      // QNanoColor  barStrokeColor(0,255,0,255);
      QNanoColor  barStrokeColor(0,255,255,255);
      p->setStrokeStyle(barStrokeColor);
      // QNanoColor  barFillColor(0,192,0,128);
      QNanoColor  barFillColor(0,208,208,128);
      p->setFillStyle(barFillColor);
      p->setLineWidth(1);

      float  barHeightRatio =
        plotArea.height() - ((barWidth / 4) / FIRA_FONT_RATIO);
      float  binX = 0;
      p->beginPath();
      for (auto binit = histoData.cbegin(); binit != histoData.cend(); ++binit) {
        int  barHeight = (binit->second * barHeightRatio) / maxValue;
        if (barHeight > 0) {
          p->rect(plotArea.x() + binX,
                  plotArea.y() + (plotArea.height() - barHeight),
                  barWidth, barHeight);
        }
        binX += barWidth;
      }
      p->fill();
      p->stroke();

      QNanoFont labelFont(_tableFont);
      labelFont.setPixelSize(cpArea.xaxisLabelFontSize());
      p->setFont(labelFont);
      p->setFillStyle(barStrokeColor);
      p->setTextBaseline(QNanoPainter::BASELINE_TOP);
      p->setTextAlign(QNanoPainter::QNanoPainter::ALIGN_CENTER);
      binX = 0;
      p->setTextBaseline(QNanoPainter::BASELINE_TOP);
      for (auto binit = histoData.cbegin(); binit != histoData.cend(); ++binit) {
        if ((binit->first == 100) || (binit->first == 1000) || (binit->first == 10000)
            || (binit->first == 100000)) {
          std::string  barLabel = FMT::format("{:g}", binit->first/1000.0);
          if (binit->first/1000.0 < 1) {
            barLabel = barLabel.substr(1);
          }
          p->fillText(barLabel.c_str(),
                      cpArea.xaxisLabelArea().x() + binX + barWidth,
                      cpArea.xaxisLabelArea().y() + 2);
        }
        binX += barWidth;
      }
      binX = 0;
      p->setTextBaseline(QNanoPainter::BASELINE_BOTTOM);
      labelFont.setPixelSize((barWidth / 4) / FIRA_FONT_RATIO);
      p->setFont(labelFont);
      for (auto binit = histoData.cbegin(); binit != histoData.cend(); ++binit) {
        int  barHeight = (binit->second * barHeightRatio) / maxValue;
        if (barHeight > 0) {
          std::string  count = FMT::format("{:d}", binit->second);
          p->fillText(count.c_str(), plotArea.x() + binX + barWidth/2,
                      plotArea.y() + (plotArea.height() - barHeight));
        }
        binX += barWidth;
      }

      {
        std::string  medianstr =
          FMT::format(" median {:4.4g} ms ", _candlePlot.CurrentMedian());
        p->setFillStyle(QNanoColor(0xB0, 0xFF, 0xB0, 0xFF));
        labelFont.setPixelSize(cpArea.titleFontSize());
        p->setFont(labelFont);
        p->setTextBaseline(QNanoPainter::BASELINE_TOP);
        p->setTextAlign(QNanoPainter::ALIGN_RIGHT);
        p->fillText(medianstr.c_str(),
                    cpArea.plotArea().x() + cpArea.plotArea().width() - 2,
                    cpArea.titleArea().y() + 4);
      }
          
      //  xxxxx
      _candlePlot.drawPktLoss(p, cpArea);
      
      p->setFillStyle(g_blackColor);
      auto  yaxisLabelArea = cpArea.yaxisLabelArea();
      p->fillRect(yaxisLabelArea);
      
      labelFont.setPixelSize(cpArea.yaxisLabelFontSize());
      p->setFont(labelFont);
      p->setTextAlign(QNanoPainter::ALIGN_LEFT);
      p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
      p->setFillStyle(QNanoColor(0,255,128,255));
      p->fillText(".1", yaxisLabelArea.x() + 4,
                  (yaxisLabelArea.y() + yaxisLabelArea.height())
                  - toLogScale(0.1, yaxisLabelArea.height(), .25));
      p->fillText("1", yaxisLabelArea.x() + 4,
                  (yaxisLabelArea.y() + yaxisLabelArea.height())
                  - toLogScale(1, yaxisLabelArea.height(), .25));
      p->fillText("10", yaxisLabelArea.x() + 4,
                  (yaxisLabelArea.y() + yaxisLabelArea.height())
                  - toLogScale(10, yaxisLabelArea.height(), .25));
      p->fillText("100", yaxisLabelArea.x() + 4,
                  (yaxisLabelArea.y() + yaxisLabelArea.height())
                  - toLogScale(100, yaxisLabelArea.height(), .25));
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
      float normalizedAngle = angleRad;
      if (normalizedAngle > (2 * M_PI)) {
        normalizedAngle -= (2 * M_PI);
      }
      bool  flipped = false;
      if ((normalizedAngle > M_PI_2) && (normalizedAngle < (M_PI + M_PI_2))) {
        flipped = true;
      }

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

      p->setLineWidth(1.5);
      
      bool  highlight = NodeInSecondHandPath(angleRad, boxWidth / 1.9);
      int  labelX;
      if (pingData.pktLoss < 99) {
        if (highlight) {
          p->setStrokeStyle("#B0FFB0");
          p->setFillStyle(QNanoColor(0,255,0,255));
        }
        else {
          p->setStrokeStyle("#00FF40");
          p->setFillStyle("#008020");
        }
        p->beginPath();
        if (flipped) {
          p->arc(0, 0, toLogScale(pingData.rttStats[0] / 1000.0, size),
                 boxWidth / 1.9, 0, QNanoPainter::WINDING_CCW);
        }
        else {
          p->arc(0, 0, toLogScale(pingData.rttStats[0] / 1000.0, size),
                 -boxWidth / 1.9, 0, QNanoPainter::WINDING_CW);
        }
        p->moveTo(toLogScale(pingData.rttStats[0] / 1000.0, size), 0);
        p->lineTo(toLogScale(pingData.rttStats[4] / 1000.0, size), 0);
        if (flipped) {
          p->arc(0, 0, toLogScale(pingData.rttStats[4] / 1000.0, size),
                 0, -boxWidth / 1.9, QNanoPainter::WINDING_CCW);
        }
        else {
          p->arc(0, 0, toLogScale(pingData.rttStats[4] / 1000.0, size),
                 0, boxWidth / 1.9, QNanoPainter::WINDING_CW);
        }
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

      if (pingData.last.RttUsecs() < 0xFFFFFFFF) {
        float  lastX = toLogScale(pingData.last.RttUsecs() / 1000.0, size);
        p->beginPath();
#if 0
        p->circle(lastX, 0, size / 225.0);
#else
        p->rect(lastX - size / 450.0, -size / 450.0, size / 225.0, size / 225.0);
#endif
        p->setFillStyle("#B0FFB0");
        p->fill();
      }
      
      //  label
      if (highlight) {
        p->setFont(g_fontFiraBold);
        p->setFillStyle("#B0FFB0");
      }
      else {
        p->setFont(g_fontFiraRegular);
        p->setFillStyle("#B0FFB0");
      }

      if (flipped) {
        p->save();
        p->translate(labelX, 2);
        p->rotate(M_PI);
        p->setTextAlign(QNanoPainter::QNanoPainter::ALIGN_RIGHT);
        p->fillText(pingData.host.c_str(), 0, 0);
        p->restore();
      }
      else {
        p->fillText(pingData.host.c_str(), labelX, -2);
      }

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
        p->save();
        p->translate(center.x(), center.y());
        float  angleRad = (_rotationDegrees * M_PI) / 180.0;
        p->rotate(angleRad);
        
        // QNanoFont font3(QNanoFont::DEFAULT_FONT_NORMAL);
        QNanoFont font3(_senseFont);
        float  fontSize = size / (_data.size() * 1.5);
        if (fontSize > 24) {
          fontSize = 24;
        }
        font3.setPixelSize(fontSize);
        
        p->setFont(font3);
        float  boxWidth = M_PI / (1.25 * _data.size());
        if (boxWidth > M_PI / 12) {
          boxWidth = M_PI / 12;
        }
        p->setTextBaseline(QNanoPainter::BASELINE_BOTTOM);
        p->setTextAlign(QNanoPainter::ALIGN_LEFT);
        for (const auto & node : _data) {
          DrawOneNode(p, size, boxWidth, node, angleRad);
          p->rotate((2 * M_PI) / _data.size());
          angleRad += (2 * M_PI) / _data.size();
        }
        p->restore();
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
      // _rotationDegrees -= 0.15;
      _rotationDegrees -= (3.0 / PAINTS_PER_SECOND);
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
          if (_coreTempFilter.Value() == 0) {
            _coreTemp = _coreTempFilter.Value(millidegrees) / 1000.0;
          }
          else {
            _coreTemp = (float)(_coreTempFilter.Filter(millidegrees) / 1000.0);
          }
          // _coreTemp = (float)millidegrees / 1000.0;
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
        if (_cpuUtilFilter.Value() == 0) {
          _cpuUtilFilter.Value(procTime * 1000 / elapsedTime);
        }
        _cpuUtil = _cpuUtilFilter.Filter(procTime * 1000 / elapsedTime) / 10.0;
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
    void PolarWindow::UpdateInFlight(uint64_t inFlight)
    {
      _inFlight = inFlight;
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::UpdateInterfaces(const std::map<std::string,LocalInterface> & intfs)
    {
      using qrcodegen::QrCode;
      _intfs = intfs;
      for (const auto & intf : _intfs) {
        if (intf.second.IsRunning()) {
          std::string  qrUrl = "https://" + (std::string)intf.second.Addr();
          _qrcode = QrCode::encodeText(qrUrl.c_str(), QrCode::Ecc::LOW);
          break;
        }
      }
      return;
    }
    
    //------------------------------------------------------------------------
    void PolarWindow::keyPressEvent(QKeyEvent *ev)
    {
      if (Qt::Key_Q == ev->key()) {
        exit(0);
      }
      else if (Qt::Key_I == ev->key()) {
        _showQrcode = (! _showQrcode);
      }
      else if (Qt::Key_P == ev->key()) {
        grabFramebuffer().save("./screenshot.png", "PNG");
      }
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void PolarWindow::UpdateMcroverAlerts()
    {
      time_t  now = time((time_t *)0);
      if (now > (_mcroverAlerts.LastFetchTime() + 10)) {
        _mcroverAlerts.GetAlerts();
      }
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::UpdateCurrentWeather(Credence::Peer & peer)
    {
      _weatherConditions.Update(peer);
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::UpdateDailyForecasts(Credence::Peer & peer)
    {
      _dailyForecasts.Update(peer);
      return;
    }

    //------------------------------------------------------------------------
    void PolarWindow::UpdateHourlyForecasts(Credence::Peer & peer)
    {
      _hourlyForecasts.Update(peer);
      return;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
