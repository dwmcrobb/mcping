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
//!  @file DwmMcpingRttTable.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <array>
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

#include "DwmMcpingRttTable.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    struct RttColumn_t {
      size_t       idx;
      std::string  label;
      QNanoColor   color;
    };

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static const std::array<RttColumn_t,5>  sg_rttCols {{
      { 0, "min",    QNanoColor(0, 160, 0)     },
      { 1, "25th",   QNanoColor(0, 223, 0)     },
      { 2, "median", QNanoColor(176, 255, 176) },
      { 3, "75th",   QNanoColor(0, 223, 0)     },
      { 4, "95th",   QNanoColor(0, 160, 0)     }
    }};

    //------------------------------------------------------------------------
    void RttTable::DrawDataRow(QNanoPainter *p, float xorig, float yorig,
                               float width, float height,
                               std::set<size_t> & colsToDraw,
                               const PingStats & pingData)
    {
      std::string  s;
      QString      qs;
      float  x = xorig;
      qs = QString::fromStdString(FMT::format("{:>16}", pingData.host));
      p->setFillStyle(sg_rttCols[2].color);
      p->fillText(qs, x, yorig);
      x += 18 * _fontSize * FIRA_FONT_RATIO;
      if (pingData.pktLoss > 0.1) {
        p->setFillStyle(g_colorRed);
        s = FMT::format("{:3}", (uint64_t)(pingData.pktLoss));
        qs = QString::fromStdString(s);
        p->fillText(qs, x, yorig);
      }
      x += 4 * _fontSize * FIRA_FONT_RATIO;
      for (const auto col : colsToDraw) {
        s = FMT::format("  {:5.4}", pingData.rttStats[col]/1000.0);
        qs = QString::fromStdString(s);
        p->setFillStyle(sg_rttCols[col].color);
        p->fillText(qs, x, yorig);
        x += (7 * _fontSize) * FIRA_FONT_RATIO;
      }
      
      return;
    }
    
    //------------------------------------------------------------------------
    void RttTable::DrawData(QNanoPainter *p, float xorig, float yorig,
                            float width, float height,
                            std::set<size_t> & colsToDraw,
                            std::vector<PingStats> & data)
    {
      float  y = yorig + _scrollOffset;
#if 1
      size_t  curIdx = _topIndex;
      for ( ; curIdx < data.size(); ++curIdx) {
        DrawDataRow(p, xorig, y, width, height, colsToDraw, data[curIdx]);
        y += _fontSize;
        if (y > (yorig + height)) {
          _scrollOffset -= _fontSize / PAINTS_PER_SECOND;
          break;
        }
      }
      if (curIdx == data.size()) {
        for (curIdx = 0; curIdx < _topIndex; ++curIdx) {
          DrawDataRow(p, xorig, y, width, height, colsToDraw, data[curIdx]);
          y += _fontSize;
          if (y > (yorig + height)) {
            _scrollOffset -= _fontSize / PAINTS_PER_SECOND;
            break;
          }
        }
      }
      if ((_scrollOffset + _fontSize) < 0.0) {
        _scrollOffset = 0.0;
        ++_topIndex;
        if (_topIndex >= data.size()) {
          _topIndex = 0;
        }
      }
      
#else
      for (const auto & pingData : data) {
        DrawDataRow(p, xorig, y, width, height, colsToDraw, pingData);
        y += _fontSize;
      }
#endif 
      return;
    }

    //------------------------------------------------------------------------
    void RttTable::DrawColumnLabels(QNanoPainter *p, float xorig, float yorig,
                                    float width, float height,
                                    std::set<size_t> & colsToDraw)
    {
      float  x = xorig;
      p->setFillStyle(g_colorBlack);
      p->fillRect(xorig, yorig, width, _fontSize);
      p->setFillStyle(g_colorGreen);
      p->fillText(FMT::format("{:>16}","target").c_str(), x, yorig);
      x += 22 * _fontSize * FIRA_FONT_RATIO;
      std::string  s;
      QString      qs;
      for (const auto & col : colsToDraw) {
        s = FMT::format("{:>7}", sg_rttCols[col].label);
        qs = QString::fromStdString(s);
        p->fillText(qs, x, yorig);
        x += 7 * _fontSize * FIRA_FONT_RATIO;
      }
      return;
    }
    
    //------------------------------------------------------------------------
    void RttTable::Draw(QNanoPainter *p, float xorig, float yorig, float width,
                        float height, std::vector<PingStats> & data)
    {
      std::set<size_t>  colsToDraw{0,1,2,3,4};
      //  This is in reverse order to allow pop_back() (constant complexity).
      //  I'll remove 95th, min, 75th, and 25th in that order.
      std::vector<size_t>  colRemoveOrder{1,3,0,4};
        
      //  We need room for target hostname and 4 characters for packet loss,
      //  plus space for RTT columns (7 spaces each).
      size_t  numChars = 23 + (7 * sg_rttCols.size());
      _fontSize = width / (numChars * FIRA_FONT_RATIO);
      while ((_fontSize < 12) && (! colRemoveOrder.empty())) {
        numChars -= 7;
        colsToDraw.erase(colRemoveOrder.back());
        colRemoveOrder.pop_back();
        _fontSize = width / (numChars * FIRA_FONT_RATIO);
      }

      _font.setPixelSize(_fontSize);
      p->setFont(_font);

      DrawData(p, xorig, yorig + _fontSize, width, height, colsToDraw, data);
      DrawColumnLabels(p, xorig, yorig, width, height, colsToDraw);
      
      return;
    }
    
    
  }  // namespace Mcping

}  // namespace Dwm
