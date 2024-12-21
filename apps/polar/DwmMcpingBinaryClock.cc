//===========================================================================
// @(#) $DwmPath$
//===========================================================================
//  Copyright (c) Daniel W. McRobb 2024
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
//!  \file DwmMcpingBinaryClock.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include "DwmMcpingBinaryClock.hh"
namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void BinaryClock::paint(QNanoPainter *p, float windowSize,
                            const struct tm & tms)
    {
      int  height = windowSize / 8;
      int  blockHeight = height / 6;
      int  x = 20;
      int  top = (windowSize - 38) - height;
      int  y = top;

      p->setFillStyle("#00FF00");
      p->setStrokeStyle("#00FF00");
      p->setLineWidth(1);
      
      for (int b = 4; b >= 0; --b) {
        if ((tms.tm_hour >> b) & 0x1) {
          p->fillRect(x, y, blockHeight, blockHeight);
        }
        else {
          p->strokeRect(x, y, blockHeight, blockHeight);
        }
        y += blockHeight + 3;
      }
      x += blockHeight + 3;
      y = top;
      for (int b = 5; b >= 0; --b) {
        if ((tms.tm_min >> b) & 0x01) {
          p->fillRect(x, y, blockHeight, blockHeight);
        }
        else {
          p->strokeRect(x, y, blockHeight, blockHeight);
        }
        y += blockHeight + 3;
      }
      x += blockHeight + 3;
      y = top;
      for (int b = 5; b >= 0; --b) {
        if ((tms.tm_sec >> b) & 0x01) {
          p->fillRect(x, y, blockHeight, blockHeight);
        }
        else {
          p->strokeRect(x, y, blockHeight, blockHeight);
        }
        y += blockHeight + 3;
      }
      return;
    }
    
    
  }  // namespace Mcping

}  // namespace Dwm
