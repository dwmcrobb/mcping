//===========================================================================
// @(#) $DwmPath$
//===========================================================================
//  Copyright (c) Daniel W. McRobb 2025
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
//!  \file DwmMcpingArpScanner.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include "DwmIpv4Prefix.hh"
#include "DwmLocalInterfaces.hh"
#include "DwmPcap.hh"
#include "DwmDnsResolver.hh"
#include "DwmMcpingArpRequest.hh"
#include "DwmMcpingArpScanner.hh"

namespace Dwm {

  namespace Mcping {

    using namespace std;

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static bool SetupPcap(Dwm::Pcap & pc, const Dwm::LocalInterface & intf)
    {
      bool  rc = true;
      if (pc.Create(intf.Name())) {
        if (pc.SetSnaplen(1500)) {
          if (pc.SetImmediateMode(true)) {
            if (pc.Activate()) {
              rc = true;
            }
            else { cerr << "Failed to activate pcap\n"; }
          }
          else { cerr << "Failed to set pcap immediate mode\n"; }
        }
        else { cerr << "Failed to set pcap snap length\n"; }
      }
      else { cerr << "Failed to create pcap for " << intf.Name() << '\n'; }
      
      return rc;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static void PcapCallback(unsigned char *user, const struct pcap_pkthdr *h,
                             const unsigned char *bytes)
    {
      ArpPacket  rcvPacket;
      if (rcvPacket.Read(bytes, h->caplen)) {
        vector<ArpResult>  *found = (vector<ArpResult> *)user;
        auto  srcIpv4 = rcvPacket.Payload().SourceIpv4();
        auto  it = find_if(found->begin(), found->end(),
                           [&] (const auto & e)
                           { return (e.ipv4Addr == srcIpv4); });
        if (it == found->end()) {
          ArpResult  ar {
            rcvPacket.EthHdr().Source(),
            rcvPacket.Payload().SourceIpv4(),
            ""
          };
          found->push_back(ar);
        }
      }
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static void ScanPrefix(Dwm::Pcap & pc, const Dwm::LocalInterface & intf,
                           Dwm::Ipv4Prefix pfx,
                           std::vector<ArpResult> & found)
    {
      Dwm::Ipv4Address  addr = pfx.FirstAddress();
      while (addr <= pfx.LastAddress()) {
        ArpRequest  arpReq(intf, addr);
        uint8_t     pktbuf[1500];
        uint8_t    *p = pktbuf;
        size_t      reqLen = arpReq.Write(p, sizeof(pktbuf));
        pc.SendPacket(pktbuf, reqLen);
        if (pc.RecvPacketReady({0, 20000})) {
          pc.Dispatch(1, PcapCallback, (uint8_t *)&found);
        }
        ++addr;
      }
      //  Wait for stragglers.
      for (uint8_t i = 0; i < 10; ++i) {
        if (pc.RecvPacketReady({0, 20000})) {
          pc.Dispatch(1, PcapCallback, (uint8_t *)&found);
        }
      }
      return;
    }

    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static void ScanIntf(const Dwm::LocalInterface & intf,
                         vector<ArpResult> & found)
    {
      Dwm::Pcap  pc;
      if (SetupPcap(pc, intf)) {
        string  pcapExpr("arp[6:2] = 2 and ether dst "
                         + (string)intf.MacAddr());
        if (pc.SetFilter(pcapExpr, true)) {
          Dwm::Ipv4Prefix  pfx(intf.Addr(), intf.Mask());
          ScanPrefix(pc, intf, pfx, found);
          
          for (const auto & alias : intf.Aliases()) {
            pfx.Set(alias.Addr(), alias.Mask());
            ScanPrefix(pc, intf, pfx, found);
          }
        }
      }
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static void ScanIntf(const Dwm::LocalInterface & intf,
                         Config & config)
    {
      config.Interfaces().erase(intf.Name());
      Dwm::Pcap  pc;
      if (SetupPcap(pc, intf)) {
        string  pcapExpr("arp[6:2] = 2 and ether dst "
                         + (string)intf.MacAddr());
        if (pc.SetFilter(pcapExpr, true)) {
          Dwm::Ipv4Prefix  pfx(intf.Addr(), intf.Mask());
          vector<ArpResult>  found;
          ScanPrefix(pc, intf, pfx, found);
          if (! found.empty()) {
            config.Interfaces()[intf.Name()].Name(intf.Name());
            auto & network = config.Interfaces()[intf.Name()].Ip4Networks()[pfx];
            network.Prefix(pfx);
            for (const auto & fe : found) {
              Config::Target  target;
              target.MacAddr(fe.macAddr);
              target.Ip4Addr(fe.ipv4Addr);
              target.Name(fe.name);
              network.IcmpTargets()[target.Ip4Addr()] = target;
            }
          }
          for (const auto & alias : intf.Aliases()) {
            pfx.Set(alias.Addr(), alias.Mask());
            found.clear();
            ScanPrefix(pc, intf, pfx, found);
            if (! found.empty()) {
              config.Interfaces()[intf.Name()].Name(intf.Name());
              auto & network = config.Interfaces()[intf.Name()].Ip4Networks()[pfx];
              network.Prefix(pfx);
              for (const auto & fe : found) {
                Config::Target  target;
                target.MacAddr(fe.macAddr);
                target.Ip4Addr(fe.ipv4Addr);
                target.Name(fe.name);
                network.IcmpTargets()[target.Ip4Addr()] = target;
              }
            }
          }
        }
      }
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    static std::string RemoveSearchDomain(const Dns::Resolver & resolver,
                                          std::string name)
    {
      string  rc = name;
      for (const auto & domain : resolver.SearchList()) {
        size_t  idx = name.rfind(domain);
        if (string::npos != idx) {
          if ((idx + domain.size()) == name.size()) {
            rc = name.erase(idx - 1);
            break;
          }
        }
      }
      return rc;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool ArpScanner::Scan(string intf, vector<ArpResult> & results)
    {
      results.clear();
      map<string,Dwm::LocalInterface>  localInterfaces;
      if (Dwm::GetLocalInterfaces(localInterfaces)) {
        auto  it = localInterfaces.find(intf);
        if (it != localInterfaces.end()) {
          ScanIntf(it->second, results);
          Dns::Resolver  resolver;
          for (auto & result : results) {
            in_addr  inAddr = { .s_addr = result.ipv4Addr.Raw() };
            vector<string>  names;
            if (resolver.GetHostByAddr(inAddr, names)) {
              result.name = RemoveSearchDomain(resolver, names.front());
            }
          }
        }
      }
      return (! results.empty());
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool ArpScanner::Scan(string intf, Config & config)
    {
      bool  rc = false;
      map<string,Dwm::LocalInterface>  localInterfaces;
      if (Dwm::GetLocalInterfaces(localInterfaces)) {
        auto  it = localInterfaces.find(intf);
        if (it != localInterfaces.end()) {
          ScanIntf(it->second, config);
          auto  iit = config.Interfaces().find(intf);
          if (iit != config.Interfaces().end()) {
            Dns::Resolver  resolver;
            for (auto & network : iit->second.Ip4Networks()) {
              for (auto & target : network.second.IcmpTargets()) {
                rc = true;
                in_addr  inAddr = { .s_addr = target.first.Raw() };
                vector<string>  names;
                if (resolver.GetHostByAddr(inAddr, names)) {
                  target.second.Name(RemoveSearchDomain(resolver, names.front()));
                }
              }
            }
          }
        }
      }
      return rc;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
