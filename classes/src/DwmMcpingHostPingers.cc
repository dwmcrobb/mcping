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
//!  \file DwmMcpingHostPingers.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

extern "C" {
  #include <unistd.h>
}

#include <chrono>

#include "DwmMcpingHostPingers.hh"

namespace Dwm {

  namespace Mcping {

    using namespace std;
    namespace ip = boost::asio::ip;

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    HostPingers::HostPingers(const std::vector<std::string> & hosts)
        : _ioContext(), _sock(_ioContext, ip::icmp::v4()), _sendThread(),
          _sendRunning(false), _recvThread(), _recvRunning(false),
          _shouldRun(false), _mtx(), _pingers(), _outpps(0)
    {
      _id = getpid() & 0xFFFF;
      SetSocketOptions();

      ip::icmp::resolver  resolver(_ioContext);
      for (const auto & host : hosts) {
        ip::icmp::endpoint  ep =
          *(resolver.resolve(ip::icmp::v4(), host, "").begin());
        ip::address_v4  addr = ep.address().to_v4();
        _hosts[host] = addr;
        _pingers[addr] = HostPinger(&_sock, _id, ep);
      }
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    HostPingers::~HostPingers()
    {
      Stop();
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool HostPingers::Start()
    {
      _shouldRun.store(true);
      _recvThread = std::thread(&HostPingers::RunReceive, this);
      while (! _recvRunning) {
        std::this_thread::sleep_for(chrono::milliseconds(100));
      }
      _sendThread = std::thread(&HostPingers::RunSend, this);
      return true;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPingers::Stop()
    {
      _shouldRun.store(false);
      if (_sendThread.joinable()) {
        _sendThread.join();
      }
      if (_recvThread.joinable()) {
        _recvThread.join();
      }
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool HostPingers::GetRttStats(const std::string & host,
                                  std::array<uint32_t,5> & stats,
                                  RttDatum & lastDatum, double & pktLoss)
    {
      bool  rc = false;
      auto  hit = _hosts.find(host);
      if (hit != _hosts.end()) {
        auto  pit = _pingers.find(hit->second);
        if (pit != _pingers.end()) {
          const RttData & rttData = pit->second.Data();
          stats = rttData.Stats();
          lastDatum = rttData.LastDatum();
          pktLoss = rttData.PacketLoss();
          rc = true;
        }
      }
      return rc;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool HostPingers::GetAllPingStats(vector<PingStats> & stats)
    {
      stats.clear();
      for (const auto & host : _hosts) {
        auto  pit = _pingers.find(host.second);
        if (pit != _pingers.end()) {
          PingStats  pingStats;
          pingStats.host = host.first;
          const RttData & rttData = pit->second.Data();
          pingStats.rttStats = rttData.Stats();
          pingStats.last = rttData.LastDatum();
          pingStats.pktLoss = rttData.PacketLoss();
          stats.push_back(pingStats);
        }
      }
      return (! stats.empty());
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPingers::GetAllDatum(vector<RttDatum> & datum) const
    {
      datum.clear();
      for (const auto & pinger : _pingers) {
        auto  pingerDatum = pinger.second.Data().GetDatum();
        datum.insert(datum.end(), pingerDatum.begin(), pingerDatum.end());
      }
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPingers::SetSocketOptions()
    {
      boost::asio::socket_base::receive_buffer_size rcvBufOption(65536);
      _sock.set_option(rcvBufOption);
      boost::asio::socket_base::send_buffer_size sndBufOption(65536);
      _sock.set_option(sndBufOption);

      boost::asio::socket_base::receive_low_watermark lowWaterOption(52);
      _sock.set_option(lowWaterOption);

      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool HostPingers::SocketReadable()
    {
      bool           rc = false;
      static fd_set  readfds;
      int            fd = _sock.native_handle();

      FD_ZERO(&readfds);
      FD_SET(fd, &readfds);
      struct timeval  timeout = { 0, 300000 };
      if (select(fd+1, &readfds, nullptr, nullptr, &timeout) > 0) {
        if (FD_ISSET(fd, &readfds)) {
          rc = true;
        }
      }
      return rc;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPingers::HandlePacket(const IcmpTimestamp & ts, size_t len,
                                   boost::asio::streambuf & buf)
    {
      Ipv4Header  ipv4Hdr;
      IcmpEcho    echo;

      buf.commit(len);
      std::istream  is(&buf);
      if (! ipv4Hdr.Read(is)) {
        return;
      }
      if (! echo.Read(is)) {
        return;
      }
      if ((echo.Id() == _id) && (echo.Type() == 0)) {
        auto  it = _pingers.find(ipv4Hdr.SrcAddr());
        if (it != _pingers.end()) {
          it->second.HandleReply(ts, len, ipv4Hdr, echo);
        }
      }
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPingers::RunSend()
    {
      auto  nextSendTime = std::chrono::steady_clock::now();

#if (defined(__FreeBSD__) || defined(__linux__))
      pthread_setname_np(_sendThread.native_handle(), "IcmpSend");
#endif

      while (_shouldRun) {
        _sendRunning = true;
        auto  roundStart = nextSendTime;
        for (auto & pinger : _pingers) {
          {
            lock_guard  lck(_mtx);
            pinger.second.Send();
          }
          nextSendTime += std::chrono::milliseconds(1000/_pingers.size());
          std::this_thread::sleep_until(nextSendTime);
        }
        _outpps = (_pingers.size() * 1000.0)
           / chrono::duration_cast<chrono::milliseconds>(nextSendTime - roundStart).count();
      }
      _sendRunning = false;
      _outpps = 0;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void HostPingers::RunReceive()
    {
      IcmpTimestamp       ts;
      size_t              len;
      ip::icmp::endpoint  sender;

#if (defined(__FreeBSD__) || defined(__linux__))
      pthread_setname_np(_recvThread.native_handle(), "IcmpRecv");
#endif

      while (_shouldRun) {
        _recvRunning = true;
        while (_shouldRun && SocketReadable()) {
          ts.SetNow();
          boost::asio::streambuf  buf;
          {
            lock_guard  lck(_mtx);
            len = _sock.receive_from(buf.prepare(65536), sender);
            HandlePacket(ts, len, buf);
          }
          // HandlePacket(ts, len, buf);
        }
      }
      _recvRunning = false;
      return;
    }

    //------------------------------------------------------------------------
    uint64_t HostPingers::InFlight() const
    {
      uint64_t  rc = 0;
      lock_guard  lck(_mtx);
      for (const auto & pinger : _pingers) {
        rc += pinger.second.InFlight();
      }
      return rc;
    }
    
        
  }  // namespace Mcping

}  // namespace Dwm
