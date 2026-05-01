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
          // p->setFillStyle(g_colorOrange);
          p->setFillStyle(QNanoColor(255,128,128));
          p->fillText(qstr, x, y);
        }
      }
      else {
        p->setFillStyle(g_colorLightGreen);
        p->fillText(alertLine.c_str(), x, y);
      }
    }

    //------------------------------------------------------------------------
    static void DrawTitleFill(QNanoPainter *p, const QSizeF & titleFillSize)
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
      return;
    }

    //------------------------------------------------------------------------
    static void DrawAlertsFrame(QNanoPainter *p, const QSizeF & titleFillSize,
                                float width, float y)
    {
      p->beginPath();
      p->moveTo(0, titleFillSize.height());
#if 1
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
#else
      p->lineTo((_maxAlertWidth - (titleFillSize.height() / 3)) - 2,
                titleFillSize.height());
      p->arcTo(_maxAlertWidth - 2, titleFillSize.height(),
               _maxAlertWidth - 2, titleFillSize.height() * 4 / 3.0,
               titleFillSize.height() / 3);
      p->lineTo(_maxAlertWidth - 2, y - (titleFillSize.height() / 3));
      p->arcTo(_maxAlertWidth - 2, y,
               (_maxAlertWidth - titleFillSize.height() / 3) - 2, y,
               titleFillSize.height() / 3);
      p->lineTo(titleFillSize.height() / 3, y);
      p->arcTo(0, y, 0, y - titleFillSize.height() / 3,
               titleFillSize.height() / 3);
#endif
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
        float  fontSize = width / ((_maxAlertWidth + 5) * FIRA_FONT_RATIO);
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
#if 1
            if (_rotateIndex) {
              std::rotate(_alerts.begin(), _alerts.begin() + 1,
                          _alerts.end());
            }
#endif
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
          DrawAlertLine(p, x, y, alert, fontSize);
          y += fontSize;
          if (y > (height - 4)) {
            _needScrolling = true;
            break;
          }
        }
#if 0
        if (y < height) {
          _drawnHeight = y;
        }
#endif
        
#if 1
        //  draw title fill
        p->setFillStyle(QNanoColor(0,0,0));
        p->fillRect(0, 0, width, fontSize + 4);
        p->setStrokeStyle(titleBgColor);
        p->setFillStyle(titleBgColor);
        QSizeF  titleFillRect(fontSize * 15.5 * FIRA_FONT_RATIO, fontSize + 4);
        DrawTitleFill(p, titleFillRect);

        //  draw alert frame
        p->setStrokeStyle(g_colorRed);
        DrawAlertsFrame(p, titleFillRect,
                        (_maxAlertWidth + 5) * fontSize * FIRA_FONT_RATIO,
                        y > height ? height : y);
#endif
        //  draw title text
        p->setFillStyle(g_colorWhite);
        p->fillText("mcrover alerts", x, 2);
        p->restore();
      }
      
      return;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
