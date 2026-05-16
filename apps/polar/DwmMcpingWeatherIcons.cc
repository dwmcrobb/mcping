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
//!  @file DwmMcpingWeatherIcons.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <cmath>

#include "DwmMcpingUIGlobals.hh"
#include "DwmMcpingWeatherIcons.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    void DrawCloud(QNanoPainter *p, float xorig, float yorig, float width,
                   float height, QNanoColor color)
    {
      float  aspectRatio = 7.5 / 4;
      float  baseRadius = width / 4;
      if ((width / aspectRatio) > height) {
        baseRadius = height / 2;
      }

      p->setFillStyle(color);
      p->beginPath();
      float  centerX = xorig + (1.75 * baseRadius);
      float  centerY = yorig + baseRadius;
      p->circle(centerX, centerY, baseRadius);

      centerX = xorig + baseRadius / 2;
      centerY = yorig + (1.5 * baseRadius);
      p->circle(centerX, centerY, baseRadius / 2);
      centerX = xorig + (3 * baseRadius);
      centerY = yorig + (1.25 * baseRadius);
#if 0
      p->moveTo(xorig + baseRadius / 2, yorig + (2.5 * baseRadius));
      p->lineTo(centerX, yorig + (2.5 * baseRadius));
#endif
      p->circle(centerX, centerY, baseRadius * .75);
#if 1
      p->rect(xorig + baseRadius / 2, yorig + (1.5 * baseRadius),
              2.5 * baseRadius, baseRadius / 2);
#endif
#if 0
      p->closePath();
#endif
      p->fill();
      
      return;
    }

    //------------------------------------------------------------------------
    void DrawRainDrop(QNanoPainter *p, float xorig, float yorig, float width,
                      float height)
    {
      float  radius = height / 4;
      if (radius > (width / 2)) {
        radius = width / 2;
      }
      p->beginPath();
      p->moveTo(xorig + radius, yorig);
      p->lineTo(xorig + (radius * 2), yorig + (radius * 3));
      p->arc(xorig + radius, yorig + (radius * 3),
             radius, 0, M_PI, QNanoPainter::WINDING_CW);
      p->closePath();
      p->setStrokeStyle(QNanoColor(0,255,255));
      p->setFillStyle(QNanoColor(0,176,255));
      p->fill();
      p->stroke();
      
      return;
    }

    void DrawRainCloud(QNanoPainter *p, float xorig, float yorig, float width,
                       float height)
    {
      DrawCloud(p, xorig, yorig, width, height, QNanoColor(192,192,192));
      DrawRainDrop(p, xorig + (1.75 * width) / 4, yorig + height / 2, width, height);
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void DrawLightning(QNanoPainter *p, float xorig, float yorig, float width,
                       float height)
    {
      float aspectRatio = 2;
      float base = height / 6;
      if (base > (width / 3)) {
        base = width / 3;
      }

      p->beginPath();
      p->moveTo(xorig + base * 2, yorig);
      p->lineTo(xorig + base * 2, yorig + (base * 3));
      p->lineTo(xorig + (base * 3), yorig + (base * 3));
      p->lineTo(xorig + base, yorig + (base * 6));
      p->lineTo(xorig + base, yorig + (base * 3));
      p->lineTo(xorig, yorig + (base * 3));
      p->closePath();

      p->setFillStyle(QNanoColor(255,255,0));
      p->setStrokeStyle(QNanoColor(255,165,0));
      
      p->fill();
      p->stroke();
      return;
    }
    
    //------------------------------------------------------------------------
    void DrawSun(QNanoPainter *p, float xorig, float yorig, float width,
                 float height)
    {
      float  size = width;
      if (width > height) {
        size = height;
      }
      p->save();
      p->translate(xorig, yorig);
      QNanoRadialGradient  grad(0, 0, size / 2);
      grad.setStartColor(QNanoColor(255,255,0));
      grad.setEndColor(QNanoColor(255,165,0));
      
      p->beginPath();
      p->circle(0, 0, size / 3);
      for (float angle = 0; angle < M_PI * 2; angle += M_PI_2 / 2) {
        p->ellipse((size * 5) / 12.0, 0, size / 12, size / 24);
        p->rotate(M_PI_2 / 2);
      }
      p->setFillStyle(grad);
      p->fill();

      p->restore();
      
      return;
    }

  }  // namespace Mcping

}  // namespace Dwm
