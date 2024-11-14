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
//!  \file DwmMcpingTargetPlotElements.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGTARGETPLOTELEMENTS_HH_
#define _DWMMCPINGTARGETPLOTELEMENTS_HH_

#include <array>
#include <string>
#include <qcustomplot.h>

#include "DwmMcpingRttDatum.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class TargetPlotElements
    {
    public:
      TargetPlotElements(QCustomPlot *plot,
                         QSharedPointer<QCPAxisTickerText> xTicker,
                         int index, const char *name);

      void Update(const std::array<uint32_t,5> & stats,
                  const Dwm::Mcping::RttDatum  & lastDatum,
                  double pktLoss);
      void SetStatBoxBrushInactive();
      void SetStatBoxBrushActive();
      void SetBarInactive();
      
    private:
      std::string         _bgLayer;
      std::string         _barLayer;
      std::string         _boxLayer;
      QCustomPlot        *_plot;
      QCPBars            *_bg;
      QCPStatisticalBox  *_box;
      QCPBars            *_bar;

      void SetStatBoxPens(const QColor & color);
      void SetStatBoxOutlierStyle();
      void SetBgBrushActive();
      void SetBarActive();
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGTARGETPLOTELEMENTS_HH_
