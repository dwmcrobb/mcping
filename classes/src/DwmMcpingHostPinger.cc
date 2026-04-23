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
//!  \file DwmMcpingHostPinger.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

extern "C" {
  #include <sodium.h>
}

#include <algorithm>
#include <iostream>

#include "DwmSysLogger.hh"
#include "DwmMcpingHostPinger.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    HostPinger::HostPinger(boost::asio::ip::icmp::socket *sock, uint16_t id,
                           const boost::asio::ip::icmp::endpoint & destination)
        : _sock(sock), _dest(destination), _seq(1), _id(id), _sentMtx()
    {}

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    HostPinger::HostPinger(const HostPinger & pinger)
        : _sock(pinger._sock), _dest(pinger._dest), _seq(pinger._seq),
          _id(pinger._id), _rttData(pinger._rttData), _sent(pinger._sent),
          _sentMtx()
    {}
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    HostPinger & HostPinger::operator = (const HostPinger & pinger)
    {
      if (&pinger != this) {
        _sock = pinger._sock;
        _dest = pinger._dest;
        _seq = pinger._seq;
        _id = pinger._id;
        _rttData = pinger._rttData;
        _sent = pinger._sent;
      }
      return *this;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPinger::Send()
    {
      std::array<uint8_t,32>  data;
      randombytes_buf((void *)data.data(), 32);
      Dwm::Mcping::IcmpEcho   echoReq(_id, _seq, data);
      echoReq.Sequence(_seq);
      echoReq.SetWhenNow();
      echoReq.SetChecksum();
      try {
        _sock->send_to(boost::asio::buffer(&echoReq, sizeof(echoReq)), _dest);
      }
      catch (...) {
        FSyslog(LOG_DEBUG, "send_to({}) failed", _dest.address().to_string());
      }
      {
        std::lock_guard  lck(_sentMtx);
        _sent.push_front(SentId(echoReq.When(), _seq, data));
        HandleDrops();
      }
      ++_seq;
      return;
    }
        
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPinger::HandleReply(const IcmpTimestamp & ts, size_t len,
                                 const Ipv4Header & ipv4Hdr,
                                 const IcmpEcho & echo)
    {
      IcmpTimestamp  rtt = ts;
      std::lock_guard  lck(_sentMtx);
      auto  sentit =
        std::find_if(_sent.begin(), _sent.end(),
                     [&] (const auto & sent)
                     { return ((sent.SendTime() == echo.When())
                               && (sent.Sequence() == echo.Sequence())
                               && (sent.Data() == echo.Data())); });
      if (sentit != _sent.end()) {
        rtt -= echo.When();
        uint64_t  rttUsecs = (rtt.Secs() * 1000000) + rtt.Usecs();
        RttDatum  datum(echo.When(), rttUsecs);
        _rttData.AddDatum(datum);
        _sent.erase(sentit);
      }
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPinger::HandleDrops()
    {
      IcmpTimestamp  now(true);
      for (auto it = _sent.begin(); it != _sent.end(); ) {
        if ((now - it->SendTime()).Secs() >= 3) {
          RttDatum  datum(it->SendTime(), 0xFFFFFFFF);
          _rttData.AddDatum(datum);
          it = _sent.erase(it);
        }
        else {
          ++it;
        }
      }
    }

    //------------------------------------------------------------------------
    uint32_t HostPinger::InFlight() const
    {
      std::lock_guard  lck(_sentMtx);
      return _sent.size();
    }
    
  }  // namespace Mcping

}  // namespace Dwm
