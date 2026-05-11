//===========================================================================
//  Copyright (c) Daniel W. McRobb 2024, 2026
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
//!  \file DwmMcpingPolarWindow.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGPOLARWINDOW_HH_
#define _DWMMCPINGPOLARWINDOW_HH_

#include <ctime>
#include <fstream>
#include <vector>

#include <QKeyEvent>

#include "DwmLocalInterfaces.hh"
#include "DwmRusage.hh"
#include "DwmTimeValue64.hh"
#include "DwmMcpingHostPingers.hh"
#include "DwmMcpingHistogramData.hh"
#include "DwmMcpingBinaryClock.hh"
#include "DwmMcpingLowPassFilter.hh"
#include "DwmMcpingCandlePlot.hh"
#include "DwmMcpingMcroverAlerts.hh"
#include "DwmMcpingMcweatherCurrentConditions.hh"
#include "DwmMcpingMcweatherDailyForecasts.hh"
#include "DwmMcpingMcweatherHourlyForecasts.hh"
#include "DwmMcpingRttTable.hh"

#include "qnanowindow.h"
#include "qnanopainter.h"
#include "qrcodegen.hh"

extern std::ofstream  g_debugstream;
    
namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class PolarWindow
      : public QNanoWindow
    {
    public:
      PolarWindow();

      void paint(QNanoPainter *p) override;

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      void Update(uint64_t outpps, uint64_t inFlight,
                  const std::vector<PingStats> & pingStats)
      {
        _data = pingStats;
        double  pktLoss = 0;
        std::vector<uint32_t>  newSamples;
        for (const auto & pingStat : _data) {
          pktLoss += pingStat.pktLoss;
          newSamples.push_back(pingStat.last.RttUsecs());
        }
        if (! newSamples.empty()) {
          _candlePlot.AddData(pktLoss / _data.size(), newSamples);
        }
        UpdateCoreTemp();
        UpdateCPUUtil();
        UpdateOutPPS(outpps);
        UpdateInFlight(inFlight);
      }

      void UpdateHistogram(const std::vector<RttDatum> & datum)
      {
        _histogramData.Populate(datum);
      }

      void UpdateInterfaces(const std::map<std::string,LocalInterface> & intfs);
      void UpdateMcroverAlerts();
      void UpdateCurrentWeather(Credence::Peer & peer);
      void UpdateDailyForecasts(Credence::Peer & peer);
      void UpdateHourlyForecasts(Credence::Peer & peer);
      
      void RotateToNextNode();
      void IncrementRotation();

    protected:
      void keyPressEvent(QKeyEvent *ev) override;
      
    private:
      std::vector<PingStats>                _data;
      HistogramData                         _histogramData;
      int                                   _histoHeight;
      std::deque<std::vector<uint32_t>>     _rttSamples;
      double                                _rotationDegrees;
      QNanoFont                             _tableFont;
      QNanoFont                             _senseFont;
      BinaryClock                           _binaryClock;
      TimeValue64                           _currentTime;
      float                                 _secHandRad;
      LowPassFilter<uint32_t,15,LowPassFilterDivisor16>  _coreTempFilter;
      float                                 _coreTemp;
      Rusage                                _rusage;
      TimeValue64                           _rusageTime;
      LowPassFilter<uint32_t,3,LowPassFilterDivisor4>    _cpuUtilFilter;
      float                                 _cpuUtil;
      uint64_t                              _outpps;
      uint64_t                              _inFlight;
      std::map<std::string,LocalInterface>  _intfs;
      bool                                  _showQrcode;
      qrcodegen::QrCode                     _qrcode;
      CandlePlot                            _candlePlot;
      McroverAlerts                         _mcroverAlerts;
      McweatherCurrentConditions            _weatherConditions;
      McweatherDailyForecasts               _dailyForecasts;
      McweatherHourlyForecasts              _hourlyForecasts;
      RttTable                              _rttTable;
      
      void DrawClockTickMarks(QNanoPainter *p, float size,
                              const QPointF & center);
      void DrawClockDigits(QNanoPainter *p, float size,
                              const QPointF & center);
      void DrawDateTimeText(QNanoPainter *p, float size,
                            const QPointF & center,
                            const struct tm & tm);
      void DrawHourHand(QNanoPainter *p, float size, const QPointF & center,
                        const struct tm & tms);
      void DrawMinuteHand(QNanoPainter *p, float size, const QPointF & center,
                          const struct tm & tms);
      void DrawSecondHand(QNanoPainter *p, float size, const QPointF & center,
                          const struct tm & tms);
      void DrawClock(QNanoPainter *p, float size, const QPointF & center);
      void PaintRttGrid(QNanoPainter *p, float size, const QPointF & center);
      void PaintPktLossGrid(QNanoPainter *p, float size,
                            const QPointF & center);
      bool NodeInSecondHandPath(float angle, float width);
      void DrawOneNode(QNanoPainter *p, float size, float boxWidth,
                       const PingStats & pingData, float angle);
      void DrawNodes(QNanoPainter *p);
#if 0
      void DrawStatsTableRow(QNanoPainter *p, int x, int y, float fontSize,
                             const PingStats & pingData);
      void DrawStatsTable(QNanoPainter *p, float origX, float origY,
                          float width, float height);
#endif
      void DrawHistogram(QNanoPainter *p);
      void DrawCoreTemp(QNanoPainter *p, float clocksize);
      void DrawCPUUtil(QNanoPainter *p, float clocksize, QNanoFont & font);
      void DrawOutputPPS(QNanoPainter *p, float clocksize);
      void DrawInFlight(QNanoPainter *p, float clocksize);
      void DrawInterfaceStatus(QNanoPainter *p, float clocksize);
      void UpdateCoreTemp();
      void UpdateCPUUtil();
      void UpdateOutPPS(uint64_t outpps);
      void UpdateInFlight(uint64_t inFlight);
      void SetQRCode(const std::string & s);
      void DrawQRCode(QNanoPainter *p, float size);
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGPOLARWINDOW_HH_
