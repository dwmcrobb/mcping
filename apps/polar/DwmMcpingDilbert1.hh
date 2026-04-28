//===========================================================================
//  Copyright (c) Daniel W. McRobb 2020, 2026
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
//!  \file DwmMcpingDilbert1.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGDILBERT1_HH_
#define _DWMMCPINGDILBERT1_HH_

#include <map>
#include <vector>
#include <QString>

#include "DwmMcpingAsciiArt.hh"

namespace Dwm {

  namespace Mcping {

    class QNanoColorLess
    {
    public:
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      inline bool operator () (const QNanoColor & clr1,
                               const QNanoColor & clr2) const
      {
        if (clr1.red() < clr2.red()) {
          return true;
        }
        else if (clr1.red() == clr2.red()) {
          if (clr1.green() < clr2.green()) {
            return true;
          }
          else if (clr1.green() == clr2.green()) {
            if (clr1.blue() < clr2.blue()) {
              return true;
            }
            else if (clr1.blue() == clr2.blue()) {
              return (clr1.alpha() < clr2.alpha());
            }
          }
        }
        return false;
      }
    };
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class Dilbert1
      : public AsciiArt
    {
    public:
      int Height() const override;
      int Width() const override;
      void Draw(QNanoPainter *p, float origX, float origY,
                float size) override;

    private:
      std::map<QNanoColor,std::vector<QString>,QNanoColorLess>  _masked;

      void MakeMasked();
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGDILBERT1_HH_
