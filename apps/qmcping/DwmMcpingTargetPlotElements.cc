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
//!  \file DwmMcpingTargetPlotElements.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include "DwmMcpingTargetPlotElements.hh"

namespace Dwm {

  namespace Mcping {

    using namespace std;
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    TargetPlotElements::TargetPlotElements(QCustomPlot *plot,
                                           QSharedPointer<QCPAxisTickerText> xTicker,
                                           int index, const char *name)
        : _plot(plot)
    {
      _bgLayer = string(name) + "_bg";
      _barLayer = string(name) + "_bar";
      _boxLayer = string(name) + "_box";

      plot->addLayer(_barLayer.c_str(), 0);
      plot->addLayer(_boxLayer.c_str(), plot->layer(_barLayer.c_str()));
      plot->addLayer(_bgLayer.c_str(), plot->layer(_boxLayer.c_str()));

      _bg = new QCPBars(plot->xAxis, plot->yAxis2);
      _bg->setLayer(_bgLayer.c_str());
      _bg->layer()->setMode(QCPLayer::lmBuffered);
      _bg->setPen(Qt::NoPen);
      _bg->setBrush(QColor(0,0,0,0));
      _bg->setWidthType(QCPBars::wtPlotCoords);
      _bg->setWidth(2);
      
      QCPBarsData  bgData(index, 100.0);
      QCPBarsDataContainer  bgDataC;
      bgDataC.add(bgData);
      _bg->data()->set(bgDataC);
      
      _bar = new QCPBars(plot->xAxis, plot->yAxis2);
      _bar->setLayer(_barLayer.c_str());
      _bar->layer()->setMode(QCPLayer::lmBuffered);
      QPen  barPen(QColor(255,0,0,192));
      barPen.setWidth(2);
      _bar->setPen(barPen);
      _bar->setBrush(QColor(0,0,0,0));
      QCPBarsData  barData(index, 1.0);
      QCPBarsDataContainer  barDataC;
      barDataC.add(barData);
      _bar->data()->set(barDataC);
      
      _box = new QCPStatisticalBox(plot->xAxis, plot->yAxis);
      _box->setLayer(_boxLayer.c_str());
      _box->layer()->setMode(QCPLayer::lmBuffered);
      QCPStatisticalBoxData  boxData(index, 1.0, 1.0, 1.0, 1.0, 1.0,
                                     QVector<double>() << 1.0);
      QCPStatisticalBoxDataContainer  dataC;
      dataC.add(boxData);
      _box->data()->set(dataC);
      xTicker->addTick(index, name);
      SetStatBoxOutlierStyle();
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void TargetPlotElements::Update(const std::array<uint32_t,5> & stats,
                                    const Dwm::Mcping::RttDatum & lastDatum,
                                    double pktLoss)
    {
      QCPBarsData  barData(_bar->dataMainKey(0), pktLoss);
      QCPBarsDataContainer  barDataC;
      barDataC.add(barData);
      _bar->data()->set(barDataC);
      SetBarActive();

      if (pktLoss < 99) {
        _box->layer()->setVisible(true);
        QCPStatisticalBoxData
          boxData(_box->dataMainKey(0), stats[0] / 1000.0, stats[1] / 1000.0,
                  stats[2] / 1000.0, stats[3] / 1000.0, stats[4] / 1000.0,
                  QVector<double>() << lastDatum.RttUsecs() / 1000.0);
        QCPStatisticalBoxDataContainer  boxDataC;
        boxDataC.add(boxData);
        _box->data()->set(boxDataC);
        SetStatBoxBrushActive();
        _box->layer()->replot();
      }
      else {
        _box->layer()->setVisible(false);
      }

      SetBgBrushActive();
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void TargetPlotElements::SetStatBoxBrushInactive()
    {
      _bar->layer()->replot();
      
      SetStatBoxPens(QColor(0,255,0,255));
      double  key = _box->dataMainKey(0);
      double  minX = key - (_box->width() / 2);
      double  maxX = key + (_box->width() / 2);
      double  minY = _box->data()->at(0)->lowerQuartile;
      double  maxY = _box->data()->at(0)->upperQuartile;
      QPointF  topLeft = _box->coordsToPixels(minX, maxY);
      QPointF  bottomRight = _box->coordsToPixels(maxX, minY);
      QLinearGradient  gradient(topLeft, bottomRight);
      gradient.setColorAt(0, QColor(0, 100, 38, 255));
      gradient.setColorAt(1, QColor(0, 30, 12, 255));
      QBrush  brush(gradient);
      _box->setBrush(brush);
      _box->layer()->replot();
      _bg->setBrush(QColor(0,0,0,0));
      _bg->layer()->replot();
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void TargetPlotElements::SetBgBrushActive()
    {
      double  key = _bg->dataMainKey(0);
      double  minX = key - (_bg->width() / 2);
      double  maxX = key + (_bg->width() / 2);
      QPointF  topLeft = _bg->coordsToPixels(minX, 0);
      QPointF  bottomRight = _bg->coordsToPixels(maxX, 0);
      QLinearGradient  bgGradient(QPointF(topLeft.x(), 0),
                                  QPointF(bottomRight.x(), 0));
      bgGradient.setColorAt(0, QColor(0, 0, 0, 0));
      bgGradient.setColorAt(0.75, QColor(0, 255, 0, 100));
      bgGradient.setColorAt(0.751, QColor(0, 0, 0, 0));
      _bg->setBrush(QBrush(bgGradient));
      _bg->layer()->replot();
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void TargetPlotElements::SetBarInactive()
    {
      QPen  barPen(QColor(255,0,0,192));
      barPen.setWidth(2);
      _bar->setPen(barPen);
      _bar->layer()->replot();
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void TargetPlotElements::SetBarActive()
    {
      QPen  barPen(QColor(255,255,255,255));
      barPen.setWidth(2);
      _bar->setPen(barPen);

      double  key = _bar->data()->at(0)->mainKey();
      double  minX = key - (_bar->width() / 2);
      double  maxX = key + (_bar->width() / 2);
      double  minY = _bar->valueAxis()->range().lower;
      double  maxY = _bar->data()->at(0)->mainValue();
      QPointF  topLeft = _bar->coordsToPixels(minX, maxY);
      QPointF  bottomRight = _bar->coordsToPixels(maxX, minY);
      QLinearGradient  gradient(topLeft, bottomRight);
      gradient.setColorAt(0, QColor(200, 0, 0, 255));
      gradient.setColorAt(1, QColor(30, 0, 0, 255));
      QBrush  brush(gradient);
      _bar->setBrush(brush);
      _bar->layer()->replot();
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void TargetPlotElements::SetStatBoxBrushActive()
    {
      SetStatBoxPens(QColor(255,255,255,255));
      double  key = _box->dataMainKey(0);
      double  minX = key - (_box->width() / 2);
      double  maxX = key + (_box->width() / 2);
      double  minY = _box->data()->at(0)->lowerQuartile;
      double  maxY = _box->data()->at(0)->upperQuartile;
      QPointF  topLeft = _box->coordsToPixels(minX, maxY);
      QPointF  bottomRight = _box->coordsToPixels(maxX, minY);

      QLinearGradient  gradient(topLeft, bottomRight);
      gradient.setColorAt(0, QColor(0, 200, 200, 255));
      gradient.setColorAt(1, QColor(0, 60, 60, 255));
      QBrush  brush(gradient);
      _box->setBrush(brush);
      
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void TargetPlotElements::SetStatBoxPens(const QColor & color)
    {
      QPen  pen(color);
      pen.setWidth(3);
      _box->setMedianPen(pen);
      _box->setWhiskerPen(pen);
      _box->setWhiskerBarPen(pen);
      pen.setWidth(2);
      _box->setPen(pen);
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void TargetPlotElements::SetStatBoxOutlierStyle()
    {
      QCPScatterStyle  outlierStyle;
      outlierStyle.setShape(QCPScatterStyle::ssCircle);
      QPen  outlierPen(Qt::white);
      outlierPen.setWidth(3);
      outlierStyle.setPen(outlierPen);
      outlierStyle.setBrush(QColor(0,0,0,0));
      outlierStyle.setSize(11);
      _box->setOutlierStyle(outlierStyle);
      return;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
