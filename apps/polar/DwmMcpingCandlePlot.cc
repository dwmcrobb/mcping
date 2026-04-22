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
      if (replies.size() > 1) {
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
      // p->setFillStyle(QNanoColor(0,128,255,192));
      p->setFillStyle(QNanoColor(0,128,255,255));
      p->setStrokeStyle(QNanoColor(0,128,255,255));
      p->setLineCap(QNanoPainter::CAP_BUTT);
      p->setLineWidth(2);
      float  columnIncr = width / (_setsToKeep - 1);
      if (columnIncr < 12) {
         columnIncr = 12;
      }
      float  boxWidth = columnIncr / 2;
      float  x = width - offset;
      offset += columnIncr / 20;
      p->beginPath();
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
        if (x < -columnIncr) {
          break;
        }
        float  wickTop = ToLogScale(rtts->second[4], height) * .25;
        float  boxTop = ToLogScale(rtts->second[3], height) * .25;
        float  boxBottom = ToLogScale(rtts->second[1], height) * .25;
        float  wickBottom = ToLogScale(rtts->second[0], height) * .25;
        //         p->beginPath();
#if 0
        p->rect(x, height - boxTop, boxWidth, boxTop - boxBottom);
        p->moveTo(x + boxWidth / 2, height - boxTop);
        p->lineTo(x + boxWidth / 2, height - wickTop);
        p->moveTo(x + boxWidth / 2, height - boxBottom);
        p->lineTo(x + boxWidth / 2, height - wickBottom);
#else
        p->moveTo(x + boxWidth / 2 - 1, height - wickTop);
        p->lineTo(x + boxWidth / 2 - 1, height - wickBottom);
        // p->rect(x, height - boxTop, boxWidth, boxTop - boxBottom);
#endif
        // p->stroke();
        // p->fill();
        x -= columnIncr;
      }
       p->stroke();
      // p->fill();

      x = width - offset;
      p->setLineWidth(boxWidth + 2);
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
        if (x < -columnIncr) {
          break;
        }
        float  boxTop = ToLogScale(rtts->second[3], height) * .25;
        float  boxBottom = ToLogScale(rtts->second[1], height) * .25;
        p->beginPath();
        p->moveTo(x + boxWidth / 2, height - boxTop);
        p->lineTo(x + boxWidth / 2, height - boxBottom);
        p->stroke();
        x -= columnIncr;
      }
      
      // p->beginPath();
      p->setStrokeStyle("#00FF00");
      p->setLineWidth(2);
      x = width - offset;
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
        if (x < -columnIncr) {
          break;
        }
        float  y = ToLogScale(rtts->second[2], height) * .25;
        p->beginPath();
        p->moveTo(x, height - y);
        p->lineTo(x + boxWidth, height - y);
        p->stroke();
        x -= columnIncr;
      }
      // p->stroke();
      p->restore();
      return;
    }

    //------------------------------------------------------------------------
    void CandlePlot::drawPktLoss(QNanoPainter * p, float origX, float origY,
                          float height, float width)
    {
      float  columnIncr = width / (_setsToKeep - 1);
      if (columnIncr < 12) {
         columnIncr = 12;
      }
      float  boxWidth = columnIncr / 2;
      // float  x = width - columnIncr - offset;
      float  x = width - offset;
      p->save();
      p->translate(origX, origY);
      p->setFillStyle("#FF0000");
      p->setStrokeStyle("#FF0000");
      p->setLineWidth(2);
      bool  haveCircles = false;
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
        if (x < -columnIncr) {
          break;
        }
        if (rtts->first > 0.01) {
          float  radius = boxWidth / 2;
          if (rtts->first < 0.5) {
            radius /= 2;
          }
          float  y = ToLogScale(rtts->first, height) * .25;
          p->beginPath();
          p->circle(x + boxWidth / 2 + 1, height - y, radius);
          p->fill();
          haveCircles = true;
        }
        x -= columnIncr;
      }
      if (haveCircles) {
        // p->fill();
        // p->stroke();
      }
#if 0
      p->setFillStyle(QNanoColor(0,0,0,255));
      p->setLineWidth(0);
      p->fillRect(-(columnIncr+1), 0, columnIncr, height);
#endif 
      p->restore();
      return;
    }
    
    
  }  // namespace Mcping

}  // namespace Dwm
