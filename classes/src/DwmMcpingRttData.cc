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
//!  \file DwmMcpingRttData.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <algorithm>

#include "DwmMcpingRttData.hh"

namespace Dwm {

  namespace Mcping {

    using namespace std;

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    RttData::RttData(const RttData & rttData)
        : _mtx(), _data(rttData._data)
    {}

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    RttData & RttData::operator = (const RttData & rttData)
    {
      if (this != &rttData) {
        shared_lock  theirlck(rttData._mtx);
        unique_lock  mylock(_mtx);
        _data = rttData._data;
      }
      return *this;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void RttData::AddDatum(const RttDatum & datum)
    {
      unique_lock  lck(_mtx);
      _data.push_front(datum);
      if (_data.size() > 100) {
        _data.erase(_data.begin() + 100, _data.end());
      }
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    std::array<uint32_t,5> RttData::Stats() const
    {
      std::array<uint32_t,5>  rc{0, 0, 0, 0, 0};
      deque<uint32_t>  rttValues;
      {
        shared_lock  lck(_mtx);
        for (const auto & datum : _data) {
          if (datum.RttUsecs() != 0xFFFFFFFF) {
            rttValues.push_back(datum.RttUsecs());
          }
        }
      }
      if (! rttValues.empty()) {
        //  min
        rc[0] = *std::min_element(rttValues.begin(), rttValues.end());
        //  25th percentile
        auto  it = rttValues.begin() + (rttValues.size() / 4);
        nth_element(rttValues.begin(), it, rttValues.end());
        rc[1] = *it;
        //  median
        it = rttValues.begin() + (rttValues.size() / 2);
        nth_element(rttValues.begin(), it, rttValues.end());
        rc[2] = *it;
        //  75th percentile
        it = rttValues.begin() + ((rttValues.size() * 3) / 4);
        nth_element(rttValues.begin(), it, rttValues.end());
        rc[3] = *it;
        //  95th percentile
        it = rttValues.begin() + ((rttValues.size() * 19) / 20);
        nth_element(rttValues.begin(), it, rttValues.end());
        rc[4] = *it;
      }
      return rc;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    RttDatum RttData::LastDatum() const
    {
      shared_lock  lck(_mtx);
      if (! _data.empty()) {
        return _data.front();
      }
      return RttDatum();
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    double RttData::PacketLoss() const
    {
      uint64_t  lostPackets = 0;
      uint64_t  numDatum = 0;
      {
        shared_lock  lck(_mtx);
        if (! _data.empty()) {
          numDatum = _data.size();
          for (const auto & datum : _data) {
            if (0xFFFFFFFF == datum.RttUsecs()) {
              ++lostPackets;
            }
          }
        }
      }
      if (numDatum && lostPackets) {
        return (lostPackets * (double)100.0) / numDatum;
      }
      return 0.0;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    vector<RttDatum> RttData::GetDatum() const
    {
      vector<RttDatum>  data;
      shared_lock  lck(_mtx);
      std::copy(_data.begin(), _data.end(),  std::back_inserter(data));
      return data;
    }
    
      
  }  // namespace Mcping

}  // namespace Dwm
