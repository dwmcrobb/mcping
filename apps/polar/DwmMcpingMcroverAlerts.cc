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
//!  @file DwmMcpingMcroverAlerts.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <fstream>
#include <regex>

#include "DwmDateTime.hh"
#include "DwmMcpingUIGlobals.hh"
#include "DwmMcpingMcroverAlerts.hh"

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
    void McroverAlerts::GetAlerts()
    {
      _alerts.clear();

      size_t         maxAlertWidth = 1;
      std::ifstream  is("/usr/local/var/mcroverAlerts");
      if (is) {
        Dwm::Mcrover::AlertBowl  alertBowl;
        if (alertBowl.Read(is)) {
          std::vector<std::pair<time_t,std::string>>  alerts;
          if (alertBowl.GetConcise(alerts)) {
            sort(alerts.begin(), alerts.end(),
                 [] (const auto & al1, const auto & al2)
                 { return (al1.first < al2.first); });
            for (const auto & al : alerts) {
              std::string  alertString =
                DateTime(TimeValue64(al.first,0)).Formatted("%m/%d %H:%M ");
              alertString += al.second;
              if (alertString.size() > maxAlertWidth) {
                maxAlertWidth = alertString.size();
              }
              _alerts.push_back(alertString);
            }
            if (_rotateIndex && (_rotateIndex < _alerts.size())) {
              std::rotate(_alerts.begin(), _alerts.begin() + _rotateIndex,
                          _alerts.end());
            }
          }
        }
      }
      _lastFetchTime = time((time_t *)0);
      _maxAlertWidth = maxAlertWidth;
      
      return;
    }

    //------------------------------------------------------------------------
    void DrawAlertLine(QNanoPainter *p, float x, float y,
                       const std::string & alertLine, float fontSize)
    {
      static const std::regex
        rgx("([0-9][0-9][/][0-9][0-9] [0-9][0-9][:][0-9][0-9])"
            " ([^ ]+ )([^ ]+ )(.+)",
            std::regex::ECMAScript|std::regex::optimize);
      float  whiteSpace = fontSize * FIRA_FONT_RATIO;
      std::smatch  sm;
      if (regex_match(alertLine, sm, rgx)) {
        if (sm.size() == 5) {
          QString  qstr((sm[1].str() + ' ').c_str());
          p->setFillStyle(g_colorGreen);
          p->fillText(qstr, x, y);
          x += p->textBoundingBox(qstr, 0, 0).width() + whiteSpace;
          qstr = QString::fromStdString(sm[2].str());
          // p->setFillStyle(g_colorMagenta);
          p->setFillStyle(QNanoColor(255,128,128));
          p->fillText(qstr, x, y);
          x += p->textBoundingBox(qstr, 0, 0).width() + whiteSpace;
          qstr = QString::fromStdString(sm[3].str());
          p->setFillStyle(g_colorLightGreen);
          p->fillText(qstr, x, y);
          x += p->textBoundingBox(qstr, 0, 0).width() + whiteSpace;
          qstr = QString::fromStdString(sm[4].str());
          p->setFillStyle(QNanoColor(0xFF,0x99,0x66));
          // p->setFillStyle(QNanoColor(136,153,255));
          // p->setFillStyle(QNanoColor(255,128,128));
          p->fillText(qstr, x, y);
        }
      }
      else {
        p->setFillStyle(g_colorLightGreen);
        p->fillText(alertLine.c_str(), x, y);
      }
    }

    //------------------------------------------------------------------------
    static void DrawNumAlertsFill(QNanoPainter *p,
                                  const QSizeF & titleFillSize,
                                  const std::string & numAlertsStr)
    {
      float  width = (numAlertsStr.size() + 2)
        * ((titleFillSize.height() - 2) * FIRA_FONT_RATIO);
      float  xoffset = 0;
      float  xorig = titleFillSize.width() + xoffset;
      
      p->beginPath();
      p->moveTo(xorig, 0);
      p->arcTo(xorig + titleFillSize.height() / 2, 0,
               xorig + titleFillSize.height() / 2,
               titleFillSize.height() / 2, titleFillSize.height() / 2);
      p->arcTo(xorig + titleFillSize.height() / 2,
               titleFillSize.height(),
               xorig + titleFillSize.height(),
               titleFillSize.height(), titleFillSize.height() / 2);

      p->lineTo(xorig + width + titleFillSize.height() / 2,
                titleFillSize.height());
      
      p->arcTo(xorig + width, titleFillSize.height(),
               xorig + width, titleFillSize.height() / 2,
               titleFillSize.height() / 2);
      p->arcTo(xorig + width, 0,
               xorig + width - titleFillSize.height() / 2, 0,
               titleFillSize.height() / 2);
      p->closePath();
      p->setFillStyle(QNanoColor(255,128,0));
      p->fill();

      return;
    }
    
    //------------------------------------------------------------------------
    static void DrawTitleFill(QNanoPainter *p, const QSizeF & titleFillSize,
                              const std::string & numAlertsStr)
    {
      p->beginPath();
      p->moveTo(0, titleFillSize.height());
      p->lineTo(0, titleFillSize.height() / 3);
      p->arcTo(0, 0, titleFillSize.height() / 3, 0,
               titleFillSize.height() / 3);
      p->lineTo(titleFillSize.width(), 0);
      p->arcTo(titleFillSize.width() + titleFillSize.height() / 2, 0,
               titleFillSize.width() + titleFillSize.height() / 2,
               titleFillSize.height() / 2, titleFillSize.height() / 2);
      p->arcTo(titleFillSize.width() + titleFillSize.height() / 2,
               titleFillSize.height(),
               titleFillSize.width() + titleFillSize.height(),
               titleFillSize.height(), titleFillSize.height() / 2);
      p->lineTo(0, titleFillSize.height());
      p->closePath();
      p->fill();
      p->stroke();

      DrawNumAlertsFill(p, titleFillSize, numAlertsStr);
      
      return;
    }

    //------------------------------------------------------------------------
    static void DrawAlertsFrame(QNanoPainter *p, const QSizeF & titleFillSize,
                                float width, float y)
    {
      p->beginPath();
      p->moveTo(0, titleFillSize.height());
      p->lineTo((width - (titleFillSize.height() / 3)) - 2,
                titleFillSize.height());
      p->arcTo(width - 2, titleFillSize.height(),
               width - 2, titleFillSize.height() * 4 / 3.0,
               titleFillSize.height() / 3);
      p->lineTo(width - 2, y - (titleFillSize.height() / 3));
      p->arcTo(width - 2, y, (width - titleFillSize.height() / 3) - 2, y,
               titleFillSize.height() / 3);
      p->lineTo(titleFillSize.height() / 3, y);
      p->arcTo(0, y, 0, y - titleFillSize.height() / 3,
               titleFillSize.height() / 3);
      p->closePath();
      p->stroke();
      return;
    }
    
    //------------------------------------------------------------------------
    void McroverAlerts::Draw(QNanoPainter *p, float origX, float origY,
                             float width, float height)
    {
      _drawnHeight = height;
      static const QNanoColor  titleBgColor(176,0,0);
      if (! _alerts.empty()) {
        float  fontSize = width / ((_maxAlertWidth + 7) * FIRA_FONT_RATIO);
        if (fontSize > 32)       { fontSize = 32; }
        else if (fontSize < 12)  { fontSize = 12; }

        if (! _needScrolling) {
          _scrollOffset = 0;
          _rotateIndex = 0;
        }
        else {
          if ((_scrollOffset + fontSize) < 0.0) {
            _scrollOffset = 0.0;
            ++_rotateIndex;
            if (_rotateIndex >= _alerts.size()) {
              _rotateIndex = 0;
            }
            if (_rotateIndex) {
              std::rotate(_alerts.begin(), _alerts.begin() + 1,
                          _alerts.end());
            }
          }
          else {
            _scrollOffset -= fontSize / 20.0;
          }
        }

        p->save();
        QNanoFont  font(g_fontFiraRegular);
        font.setPixelSize(fontSize);
        p->setFont(font);
        p->setTextBaseline(QNanoPainter::BASELINE_TOP);
        p->setTextAlign(QNanoPainter::ALIGN_LEFT);
        
        p->translate(origX, origY);

        float  x = 2 + (fontSize * FIRA_FONT_RATIO)/2;
        float  y = fontSize + (fontSize / 2) + _scrollOffset;

        _needScrolling = false;
        for (const auto & alert : _alerts) {
          if (y + fontSize > (height - 4)) {
            _needScrolling = true;
            p->setClipRect(0, y, width, height - y);
            DrawAlertLine(p, x, y, alert, fontSize);
            p->resetClipping();
            break;
          }
          DrawAlertLine(p, x, y, alert, fontSize);
          y += fontSize;
        }
        
        std::string  numAlertsStr = FMT::format("{}", _alerts.size());
        
        //  draw title fill
        p->setFillStyle(QNanoColor(0,0,0));
        p->fillRect(0, 0, width, fontSize + 4);
        p->setStrokeStyle(titleBgColor);
        p->setFillStyle(titleBgColor);
        QSizeF  titleFillRect(fontSize * 15.5 * FIRA_FONT_RATIO, fontSize + 4);
        DrawTitleFill(p, titleFillRect, numAlertsStr);

        //  draw number of alerts fill
        
        if (_needScrolling) {
          _drawnHeight = height;
        }
        else {
          _drawnHeight = y;
        }

        //  draw alert frame
        p->setStrokeStyle(g_colorRed);
        DrawAlertsFrame(p, titleFillRect,
                        (_maxAlertWidth + 7) * fontSize * FIRA_FONT_RATIO,
                        _drawnHeight);

        //  draw title text
        p->setFillStyle(g_colorWhite);
        p->fillText("mcrover alerts", x, 2);

        //  draw number of alerts
        QNanoFont  numAlertsFont(g_fontFiraBold);
        numAlertsFont.setPixelSize(fontSize);
        p->setFont(numAlertsFont);
        
        p->setFillStyle(QNanoColor(0,0,128));
        p->fillText(FMT::format("{}", _alerts.size()).c_str(),
                    x + titleFillRect.width() + fontSize * FIRA_FONT_RATIO,
                    4);
        
        p->restore();

      }
      else {
        _drawnHeight = 0;
      }
      return;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
