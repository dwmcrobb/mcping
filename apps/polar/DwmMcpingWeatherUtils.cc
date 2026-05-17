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
//!  @file DwmMcpingWeatherUtils.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include "DwmMcpingWeatherUtils.hh"

namespace Dwm {

  namespace Mcping {

    namespace WeatherUtils {

      QNanoColor ColorForTemperature(int temperature)
      {
        static std::array<QNanoColor,100>  tempColors;
        static std::atomic<bool>           colorsInitialized = false;
        static std::mutex                  mtx;

        std::lock_guard  lck(mtx);
        if (! colorsInitialized) {
          using  ColorEntry = std::pair<int,QNanoColor>;
      
          static const  std::array<ColorEntry,6>  k_colors = {{
              { 0,   QNanoColor(224,0,224) },  // purple
              { 35,  QNanoColor(0,176,255) },  // blue
              { 55,  QNanoColor(0,255,0)   },  // green
              { 70,  QNanoColor(255,255,0) },  // yellow
              { 85,  QNanoColor(255,165,0) },  // orange
              { 100, QNanoColor(255,0,0)   }   // red
            }};
          
          for (size_t col = 0; col < k_colors.size() - 1; ++col) {
            for (size_t i = k_colors[col].first; i < k_colors[col+1].first; ++i) {
              float  mix = ((i - k_colors[col].first)
                            / (k_colors[col+1].first - (k_colors[col].first + 1.0)));
              tempColors[i] = QNanoColor::fromMix(k_colors[col].second,
                                                  k_colors[col+1].second,
                                                  mix);
            }
          }
          colorsInitialized = true;
        }

        if (temperature < 0) {
          return tempColors[0];
        }
        else if (temperature > (tempColors.size() - 1)) {
          return tempColors[tempColors.size() - 1];
        }
        return tempColors[temperature];
      }
      
      
    }  // namespace WeatherUtils

  }  // namespace Mcping

}  // namespace Dwm
