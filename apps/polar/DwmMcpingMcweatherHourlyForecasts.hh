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
//!  @file DwmMcpingMcweatherHourlyForecasts.hh
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGMCWEATHERHOURLYFORECASTS_HH_
#define _DWMMCPINGMCWEATHERHOURLYFORECASTS_HH_

#include <array>

#include "DwmCredencePeer.hh"
#include "DwmMcweatherPeriodForecasts.hh"
#include "qnanopainter.h"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class McweatherHourlyForecasts
    {
    public:
      struct DayData
      {
        int          lowTemp;
        int          highTemp;
        std::string  dayOfWeek;
        float        x;
      };
      
      McweatherHourlyForecasts();
      
      void Update(Credence::Peer & peer);
      
      void Draw(QNanoPainter *p, float xorig, float yorig,
                float width, float height);

    private:
      std::vector<Mcweather::PeriodForecast>   _hourlyForecasts;
      std::vector<std::pair<int,QSizeF>>       _pointRatios;
      std::vector<QSizeF>                      _precipRatios;
      std::map<std::string,DayData>            _dayData;
      std::vector<double>                      _midnightMarkers;
      float                                    _minTemperature;
      float                                    _maxTemperature;
      float                                    _minY;
      float                                    _maxY;
      time_t                                   _firstTime;
      time_t                                   _lastTime;
      std::array<QNanoColor,100>               _tempColors;

      const QNanoColor & ColorForTemp(int temperature) const;
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGMCWEATHERHOURLYFORECASTS_HH_
