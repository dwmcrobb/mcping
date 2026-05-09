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
//!  \file DwmMcpingMcweatherDailyForecasts.hh
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGMCWEATHERDAILYFORECASTS_HH_
#define _DWMMCPINGMCWEATHERDAILYFORECASTS_HH_

#include "DwmCredencePeer.hh"
#include "DwmMcweatherPeriodForecasts.hh"
#include "qnanopainter.h"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class DailyForecastRects
    {
    public:
      DailyForecastRects(QNanoPainter *p, float xorig, float yorig,
                         float maxWidth, float fontSize,
                         const QString & title, const QString & detail);
      const QRectF & TitleRect() const  { return _titleRect; }
      const QRectF & DetailRect() const  { return _detailRect; }
      QRectF WholeRect() const;

    private:
      QRectF  _titleRect;
      QRectF  _detailRect;
      float   _maxWidth;
      float   _fontSize;
    };
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class McweatherDailyForecasts
    {
    public:
      McweatherDailyForecasts()
          : _lastUpdated(0), _dailyForecasts(), _scrollOffset(0.0)
      {}

      void Update(Credence::Peer & peer);
      
      void Draw(QNanoPainter *p, float xorig, float yorig,
                float height, float width);
      
    private:
      time_t                                  _lastUpdated;
      std::vector<Mcweather::PeriodForecast>  _dailyForecasts;
      float                                   _scrollOffset;
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGMCWEATHERDAILYFORECASTS_HH_
