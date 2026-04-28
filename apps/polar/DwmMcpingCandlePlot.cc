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
//!  @file DwmMcpingCandlePlot.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>

#include "DwmMcpingCandlePlot.hh"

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

extern std::ofstream  g_debugstream;

static float  offset = 0.0;

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    void CandlePlot::AddData(double pktLoss, std::vector<uint32_t> & rttData)
    {
      std::pair<float,std::array<float,5>>  newData{0,{0,0,0,0,0}};
      std::vector<uint32_t>  replies;
      for (const auto & rtt : rttData) {
        if (rtt != 0xFFFFFFFF) {
          replies.push_back(rtt);
        }
      }
      
      newData.first = pktLoss;

      auto  rttPercentile = [&] (auto & r, int percentile)
      { auto pos = r.begin() + ((percentile * r.size()) / 100);
        std::nth_element(r.begin(), pos, r.end());
        return *pos;
      };
      if (replies.size() > 0) {
        newData.second[4] = rttPercentile(replies, 95) / 1000.0;
        newData.second[3] = rttPercentile(replies, 75) / 1000.0;
        newData.second[2] = rttPercentile(replies, 50) / 1000.0;
        newData.second[1] = rttPercentile(replies, 25) / 1000.0;
        newData.second[0] = *(std::min_element(replies.begin(), replies.end())) / 1000.0;
      }
      _data.emplace_back(std::move(newData));
      if (_data.size() > _setsToKeep) {
        _data.pop_front();
      }
      offset = 0.0;
      
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    float CandlePlot::CurrentMedian() const
    {
      if (! _data.empty()) {
        return _data.back().second[2];
      }
      return 0.0;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static float ToLogScale(float value, float height)
    {
      float  rc = 0;
      if (value != 0) {
        rc = (log10f(value) + 2) * height;
      }
      return rc;
    }
    
    //------------------------------------------------------------------------
    void CandlePlot::drawCandles(QNanoPainter * p, float origX, float origY,
                                 float height, float width)
    {
#if 0
      g_debugstream << "CandlePlot::draw() origX: " << origX
                    << " origY: " << origY << " height: " << height
                    << " width: " << width << '\n' << std::flush;
#endif
      p->save();
      p->translate(origX, origY);
      // p->setFillStyle(QNanoColor(0,128,255,255));
      // p->setStrokeStyle(QNanoColor(0,128,255,255));
      p->setStrokeStyle(QNanoColor(0,192,32));
      // p->setStrokeStyle(QNanoColor(0,255,0,192));
      p->setLineCap(QNanoPainter::CAP_BUTT);
      p->setLineWidth(1.5);
      float  columnIncr = width / (_setsToKeep - 1);
      if (columnIncr < 12) {
         columnIncr = 12;
      }
      float  boxWidth = columnIncr / 2;
      float  x = width - offset;
      offset += columnIncr / 20;
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
        if (x < -columnIncr) {
          break;
        }
        if (rtts->second[2] != 0) {
          float  wickTop = ToLogScale(rtts->second[4], height) * .25;
          float  boxTop = ToLogScale(rtts->second[3], height) * .25;
          float  boxBottom = ToLogScale(rtts->second[1], height) * .25;
          float  wickBottom = ToLogScale(rtts->second[0], height) * .25;
          p->beginPath();
          p->moveTo(x + boxWidth / 2 - 1, height - wickTop);
          p->lineTo(x + boxWidth / 2 - 1, height - boxTop);
          p->moveTo(x + boxWidth / 2 - 1, height - boxBottom);
          p->lineTo(x + boxWidth / 2 - 1, height - wickBottom);
          p->stroke();
        }
        x -= columnIncr;
      }

      x = width - offset;
#if 0
      p->setLineWidth(boxWidth + 2);
#endif
      p->setFillStyle("#006000");
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
        if (x < -columnIncr) {
          break;
        }
        if (rtts->second[2] != 0) {
          float  boxTop = ToLogScale(rtts->second[3], height) * .25;
          float  boxBottom = ToLogScale(rtts->second[1], height) * .25;
          p->beginPath();
#if 0
          p->moveTo(x + boxWidth / 2, height - boxTop);
          p->lineTo(x + boxWidth / 2, height - boxBottom);
#else
          p->rect(x, height - boxTop, boxWidth, boxTop - boxBottom);
#endif
          p->stroke();
          p->fill();
          x -= columnIncr;
        }
      }
      
      p->setStrokeStyle(QNanoColor(0xB0, 0xFF, 0xB0, 0xFF));
      p->setLineWidth(2);
      x = width - offset;
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
        if (x < -columnIncr) {
          break;
        }
        if (rtts->second[2] != 0) {
          float  y = ToLogScale(rtts->second[2], height) * .25;
          p->beginPath();
          p->moveTo(x, height - y);
          p->lineTo(x + boxWidth, height - y);
          p->stroke();
        }
        x -= columnIncr;
      }
      p->restore();
      return;
    }

    //------------------------------------------------------------------------
    void CandlePlot::drawPktLoss(QNanoPainter * p, CartesianPlotArea & cpArea)
    {
      QRectF  plotArea = cpArea.plotArea();
      float  columnIncr = plotArea.width() / (_setsToKeep - 1);
      if (columnIncr < 12) {
         columnIncr = 12;
      }
      float  boxWidth = columnIncr / 2;
      float  x = plotArea.width() - offset;
      p->save();
      p->translate(plotArea.x(), plotArea.y());
      p->setFillStyle("#FF0000");
      p->setStrokeStyle("#FF0000");
      p->setLineWidth(2);
      bool  showingLoss = false;
      float currentLoss = 0;
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
        if (x < -columnIncr) {
          break;
        }
        if (rtts->first > 0.01) {
          float  radius = boxWidth / 2;
          if (rtts->first < 0.5) {
            radius /= 2;
          }
          float  y = ToLogScale(rtts->first, plotArea.height()) * .25;
          p->beginPath();
          p->circle(x + boxWidth / 2, plotArea.height() - y, radius);
          p->fill();
          showingLoss = true;
          if (rtts == _data.rbegin()) {
            currentLoss = rtts->first;
          }
        }
        x -= columnIncr;
      }
      p->restore();
      auto  yaxis2LabelArea = cpArea.yaxis2LabelArea();
      p->setFillStyle(QNanoColor(0,0,0,255));
      p->fillRect(yaxis2LabelArea);
      if (showingLoss) {
        //  draw packet loss yaxis
        QNanoFont labelFont(":fonts/FiraCode-Regular.ttf");
        labelFont.setPixelSize(cpArea.yaxis2LabelFontSize());
        p->setFont(labelFont);
        p->setTextAlign(QNanoPainter::ALIGN_RIGHT);
        p->setTextBaseline(QNanoPainter::BASELINE_MIDDLE);
        p->setFillStyle(QNanoColor(255,0,0,255));
        float  labelXPos =  yaxis2LabelArea.x() + yaxis2LabelArea.width() - 4;
        p->fillText(".1", labelXPos,
                    (yaxis2LabelArea.y() + yaxis2LabelArea.height())
                    - ToLogScale(.1, yaxis2LabelArea.height()) * .25);
        p->fillText("1", labelXPos,
                    (yaxis2LabelArea.y() + yaxis2LabelArea.height())
                    - ToLogScale(1, yaxis2LabelArea.height()) * .25);
        p->fillText("10", labelXPos,
                    (yaxis2LabelArea.y() + yaxis2LabelArea.height())
                    - ToLogScale(10, yaxis2LabelArea.height()) * .25);
        p->fillText("100", labelXPos,
                    (yaxis2LabelArea.y() + yaxis2LabelArea.height())
                    - ToLogScale(100, yaxis2LabelArea.height()) * .25);
      }

      if (currentLoss > 0) {
        auto  titleArea = cpArea.titleArea();
        auto  yaxis2LabelArea = cpArea.yaxis2LabelArea();
        std::string  lossLabel = FMT::format("{:4.4g}% loss", currentLoss);
        float roundedRectWidth =
          (lossLabel.size() + 2) * .58 * cpArea.titleFontSize();
        float roundedRectXPos = cpArea.plotArea().x() + 2;
        if (currentLoss > 0.5) {
          p->setFillStyle(QNanoColor(255,0,0,160));
          p->beginPath();
          p->roundedRect(roundedRectXPos, titleArea.y() + 2,
                         roundedRectWidth, cpArea.titleFontSize() + 4,
                         titleArea.height() / 6);
          p->fill();
          p->setFillStyle(QNanoColor(255,255,255,255));
        }
        else {
          p->setFillStyle(QNanoColor(255,0,0,255));
        }
        p->setTextAlign(QNanoPainter::ALIGN_CENTER);
        p->setTextBaseline(QNanoPainter::BASELINE_TOP);
        p->fillText(lossLabel.c_str(), roundedRectXPos + roundedRectWidth/2,
                    titleArea.y() + 4);
      }
      
#if 0
      p->setFillStyle(QNanoColor(0,0,0,255));
      p->setLineWidth(0);
      p->fillRect(-(columnIncr+1), 0, columnIncr, height);
#endif 
      // p->restore();
      return;
    }
    
    
  }  // namespace Mcping

}  // namespace Dwm
