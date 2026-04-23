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
//!  \file DwmMcpingHostPinger.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGHOSTPINGER_HH_
#define _DWMMCPINGHOSTPINGER_HH_

#include <string>
#include <boost/asio.hpp>

#include "DwmMcpingIcmpEcho.hh"
#include "DwmMcpingIpv4Header.hh"
#include "DwmMcpingRttData.hh"
#include "DwmMcpingSentId.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class HostPinger
    {
    public:
      HostPinger() = default;
      HostPinger(boost::asio::ip::icmp::socket *sock, uint16_t id,
                 const boost::asio::ip::icmp::endpoint & destination);
      HostPinger(const HostPinger & pinger);
      HostPinger & operator = (const HostPinger & pinger);
      
      void Send();
      void HandleReply(const IcmpTimestamp & ts, size_t len,
                       const Ipv4Header & ipv4Hdr, const IcmpEcho & reply);
      inline const RttData & Data() const  { return _rttData; }
      uint32_t InFlight() const;
      
    private:
      boost::asio::ip::icmp::socket    *_sock;
      boost::asio::ip::icmp::endpoint   _dest;
      uint16_t                          _seq;
      uint16_t                          _id;
      RttData                           _rttData;
      std::deque<SentId>                _sent;
      mutable std::mutex                _sentMtx;

      void HandleDrops();
    };
      
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGHOSTPINGER_HH_
