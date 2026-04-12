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
//!  @file DwmMcpingScatterPlot.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <cmath>
#include <fstream>

#include "DwmMcpingScatterPlot.hh"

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

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    void ScatterPlot::AddData(std::vector<uint32_t> & rttData)
    {
      std::pair<float,std::vector<float>>  newData;
      uint32_t  dropped = 0;
      for (const auto & rtt : rttData) {
        if (rtt == 0xFFFFFFFF) {
          ++dropped;
        }
        else {
          newData.second.push_back(rtt / 1000.0);
        }
      }
      newData.first = (dropped * 100.0) / rttData.size();
      _data.emplace_back(std::move(newData));
      if (_data.size() > _setsToKeep) {
        _data.pop_front();
      }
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
    void ScatterPlot::draw(QNanoPainter * p, float origX, float origY,
                           float height, float width)
    {
#if 0
      g_debugstream << "ScatterPlot::draw() origX: " << origX
                    << " origY: " << origY << " height: " << height
                    << " width: " << width << '\n' << std::flush;
#endif 
      p->save();
#if 0
      QNanoLinearGradient scatterGrad(origX, origY - (height * .2),
                                      origX, origY + height,
                                      QNanoColor(128,128,255,160),
                                      QNanoColor(0,255,160,160));
#else
      p->translate(origX, origY);
      QNanoLinearGradient scatterGrad(0, (height * .8),
                                      0, 0,
                                      QNanoColor(128,128,255,160),
                                      QNanoColor(0,255,160,160));
#endif
      // p->setFillStyle(scatterGrad);
      p->setFillStyle(QNanoColor(0,128,255,192));
      p->setStrokeStyle(QNanoColor(0,128,255,255));
      p->beginPath();
      float  x = width;
      float  columnIncr = width / _setsToKeep;
      float  boxWidth = (columnIncr * 2) / 3;
      for (auto rtts = _data.rbegin(); rtts != _data.rend(); ++rtts) {
#if 0
        for (const auto & rtt : rtts->second) {
          float  y = ToLogScale(rtt, height) * .25;
          p->rect(x, height - y, boxWidth, 2);
        }
#else
        auto  rttPercentile = [&] (int percentile)
        { auto pos = rtts->second.begin() + ((percentile * rtts->second.size()) / 100);
          std::nth_element(rtts->second.begin(), pos, rtts->second.end());
          return ToLogScale(*pos, height) * .25;
        };
          
        float  wickTop = rttPercentile(95);
        float  boxTop = rttPercentile(75);
        float  boxBottom = rttPercentile(25);
        float  wickBottom = *(std::min_element(rtts->second.begin(), rtts->second.end()));
        wickBottom = ToLogScale(wickBottom, height) * .25;
#if 0
        if (_data.rbegin() == rtts) {
          p->fillText(FMT::format("wickBottom: {:5.5g}", wickBottom).c_str(), width / 2, height * .1);
        }
#endif
        p->rect(x, height - boxTop, boxWidth, boxTop - boxBottom);
        p->moveTo(x + boxWidth / 2, height - boxTop);
        p->lineTo(x + boxWidth / 2, height - wickTop);
        p->moveTo(x + boxWidth / 2, height - boxBottom);
        p->lineTo(x + boxWidth / 2, height - wickBottom);
#endif
        x -= columnIncr;
      }
      p->fill();
      p->stroke();
      
      p->beginPath();
      p->setFillStyle("#FF0000");
      x = width;
      for (auto rtts = _data.crbegin(); rtts != _data.crend(); ++rtts) {
        if (rtts->first > 0.01) {
          float  y = ToLogScale(rtts->first, height) * .25;
          p->rect(x, height - y, boxWidth, 2);
        }
        x -= columnIncr;
      }
      p->fill();
      
      p->restore();
      return;
    }
    
    
  }  // namespace Mcping

}  // namespace Dwm
