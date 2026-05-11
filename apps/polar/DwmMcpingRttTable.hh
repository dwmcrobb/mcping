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
//!  @file DwmMcpingRttTable.hh
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGRTTTABLE_HH_
#define _DWMMCPINGRTTTABLE_HH_

#include <set>

#include "DwmMcpingHostPingers.hh"
#include "qnanopainter.h"
#include "DwmMcpingUIGlobals.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  Desired behavior:
    //!   - Remove columns until we get to 12 pixel or larger font size or
    //!     we get to one data column.  Priority of data columns:
    //!     1) median
    //!     2) min
    //!     3) 25th percentile
    //!     4) 75th percentile
    //!     5) 95th percentile
    //------------------------------------------------------------------------
    class RttTable
    {
    public:
      RttTable()
          : _fontSize(12), _font(g_fontFiraRegular), _topIndex(0),
            _scrollOffset(0.0)
      {}
      
      void Draw(QNanoPainter *p, float xorig, float yorig, float width,
                float height, std::vector<PingStats> & data);

      QRectF titleArea();
      QRectF columnLabelArea();

    private:
      float      _fontSize;
      QNanoFont  _font;
      size_t     _topIndex;
      float      _scrollOffset;
      
      void DrawDataRow(QNanoPainter *p, float xorig, float yorig,
                       float width, float height,
                       std::set<size_t> & colsToDraw,
                       const PingStats & pingData);
      void DrawData(QNanoPainter *p, float xorig, float yorig,
                    float width, float height,
                    std::set<size_t> & colsToDraw,
                    std::vector<PingStats> & data);
      void DrawColumnLabels(QNanoPainter *p, float xorig, float yorig,
                            float width, float height,
                            std::set<size_t> & colsToDraw);
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGRTTTABLE_HH_
