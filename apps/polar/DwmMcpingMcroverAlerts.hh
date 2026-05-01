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
//!  @file DwmMcpingMcroverAlerts.hh
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGMCROVERALERTS_HH_
#define _DWMMCPINGMCROVERALERTS_HH_

#include "DwmMcroverAlertBowl.hh"
#include "qnanopainter.h"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class McroverAlerts
    {
    public:
      McroverAlerts()
          : _lastFetchTime(0), _alerts(), _maxAlertWidth(1), _drawnHeight(0),
            _scrollOffset(0.0), _needScrolling(false), _rotateIndex(0)
      { }
      time_t LastFetchTime() const  { return _lastFetchTime; }
      void GetAlerts();
      void Draw(QNanoPainter *p, float origX, float origY,
                float width, float height);
      float DrawnHeight() const  { return _drawnHeight; }
      
    private:
      time_t                    _lastFetchTime;
      std::vector<std::string>  _alerts;
      size_t                    _maxAlertWidth;
      float                     _drawnHeight;
      float                     _scrollOffset;
      bool                      _needScrolling;
      size_t                    _rotateIndex;
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGMCROVERALERTS_HH_
