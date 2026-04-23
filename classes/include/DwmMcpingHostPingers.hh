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
//!  \file DwmMcpingHostPingers.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGHOSTPINGERS_HH_
#define _DWMMCPINGHOSTPINGERS_HH_

#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <boost/asio.hpp>

#include "DwmMcpingHostPinger.hh"

namespace Dwm {

  namespace Mcping {

    namespace ip = boost::asio::ip;

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class PingStats
    {
    public:
      std::string             host;
      std::array<uint32_t,5>  rttStats;
      RttDatum                last;
      double                  pktLoss;
    };
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class HostPingers
    {
    public:
      HostPingers(const std::vector<std::string> & hosts);
      ~HostPingers();
      bool Start();
      void Stop();
      bool GetRttStats(const std::string & host,
                       std::array<uint32_t,5> & stats,
                       RttDatum & lastDatum, double & pktLoss);

      bool GetAllPingStats(std::vector<PingStats> & stats);

      size_t NumHosts() const  { return _hosts.size(); }

      void GetAllDatum(std::vector<RttDatum> & datum) const;

      uint64_t OutPPS() const
      { return _outpps; }

      uint64_t InFlight() const;
      
    private:
      boost::asio::io_context               _ioContext;
      uint16_t                              _id;
      boost::asio::ip::icmp::socket         _sock;
      std::thread                           _sendThread;
      std::atomic<bool>                     _sendRunning;
      std::thread                           _recvThread;
      std::atomic<bool>                     _recvRunning;
      mutable std::mutex                    _mtx;
      std::atomic<bool>                     _shouldRun;
      std::map<std::string,ip::address_v4>  _hosts;
      std::map<ip::address_v4,HostPinger>   _pingers;
      std::atomic<uint64_t>                 _outpps;
      
      void SetSocketOptions();
      bool SocketReadable();
      void HandlePacket(const IcmpTimestamp & ts, size_t len,
                        boost::asio::streambuf & buf);
      void RunSend();
      void RunReceive();
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGHOSTPINGERS_HH_
