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
//!  @file DwmMcpingCartesianPlotArea.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include "DwmMcpingCartesianPlotArea.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    QRectF CartesianPlotArea::titleArea()
    {
      float  yaxis2LabelWidth = yaxis2LabelFontSize() * _fontRatio * 4;
      float  yaxisLabelWidth = yaxisLabelFontSize() * _fontRatio * 4;
      float  titleHeight = (titleFontSize() * 2) + 2;
      return QRectF(_area.x() + yaxis2LabelWidth, _area.y(),
                    _area.width() - (yaxis2LabelWidth + yaxisLabelWidth),
                    titleHeight);
    }
    
    //------------------------------------------------------------------------
    QRectF CartesianPlotArea::xaxisLabelArea()
    {
      float  yaxisLabelWidth = yaxisLabelFontSize() * _fontRatio * 4;
      float  yaxis2LabelWidth = yaxis2LabelFontSize() * _fontRatio * 4;
      float  xaxisLabelHeight = xaxisLabelFontSize() + 2;
      return QRectF(_area.x() + yaxis2LabelWidth,
                    _area.y() + (_area.height() - xaxisLabelHeight),
                    _area.width() - (yaxis2LabelWidth + yaxisLabelWidth),
                    xaxisLabelHeight);
    }
    
    //------------------------------------------------------------------------
    QRectF CartesianPlotArea::yaxisLabelArea()
    {
      float  yaxisLabelWidth = yaxisLabelFontSize() * _fontRatio * 4;
      float  yaxis2LabelWidth = yaxis2LabelFontSize() * _fontRatio * 4;
      float  xaxisLabelHeight = xaxisLabelFontSize() + 2;
      float  titleHeight = titleArea().height();
      
      return QRectF((_area.x() + _area.width()) - yaxisLabelWidth,
                    _area.y() + titleHeight,
                    yaxisLabelWidth,
                    _area.height() - (titleHeight + xaxisLabelHeight));
    }
    
    //------------------------------------------------------------------------
    QRectF CartesianPlotArea::yaxis2LabelArea()
    {
      float  xaxisLabelHeight = xaxisLabelFontSize() + 2;
      float  titleHeight = titleArea().height();
      return QRectF(_area.x(), _area.y() + titleHeight,
                    yaxis2LabelFontSize() * _fontRatio * 4,
                    _area.height() - (titleHeight + xaxisLabelHeight));
    }
    
    //------------------------------------------------------------------------
    QRectF CartesianPlotArea::plotArea()
    {
      float  xoffLeft = yaxis2LabelArea().width();
      float  xoffRight = yaxisLabelArea().width();
      float  yoffTop = titleArea().height();
      float  yoffBottom = xaxisLabelArea().height();
      return QRectF(_area.x() + xoffLeft, _area.y() + yoffTop,
                    _area.width() - (xoffLeft + xoffRight),
                    _area.height() - (yoffBottom + yoffTop));
    }
    
  }  // namespace Mcping

}  // namespace Dwm
