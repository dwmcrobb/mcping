//===========================================================================
// @(#) $Name:$
// @(#) $Id:$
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
//!  \file DwmMcPingArpPacket.hh
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMARPPACKET_HH_
#define _DWMARPPACKET_HH_

extern "C" {
  #include <arpa/inet.h>
}

#include "DwmIpv4Address.hh"
#include "DwmMacAddress.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class EthernetHeader
    {
    public:
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      MacAddress Destination() const                          { return _dst; }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      MacAddress Destination(const MacAddress & dst)    { return _dst = dst; }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      MacAddress Source() const                               { return _src; }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      MacAddress Source(const MacAddress & src)         { return _src = src; }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t EtherType() const                        { return _etherType; }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t EtherType(uint16_t etherType)
      { return _etherType = etherType; }

      std::istream & Read(std::istream & is);
    
      std::ostream & Write(std::ostream & os) const;

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      size_t Read(const uint8_t * & p, size_t plen);

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      size_t Write(uint8_t * & p, size_t plen) const;
    
    private:
      MacAddress  _dst;
      MacAddress  _src;
      uint16_t    _etherType;
    };
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class ArpHeader
    {
    public:
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t HardwareAddrFormat() const  { return _hdr.hwAddrFormat; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t ProtoAddrFormat() const     { return _hdr.protoAddrFormat; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint8_t HardwareAddrLength() const   { return _hdr.hwAddrLength; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint8_t ProtoAddrLength() const      { return _hdr.protoAddrLength; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t Operation() const           { return _hdr.operation; }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t HardwareAddrFormat(uint16_t fmt)
      { return _hdr.hwAddrFormat = fmt; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t ProtoAddrFormat(uint16_t fmt)
      { return _hdr.protoAddrFormat = fmt; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint8_t HardwareAddrLength(uint8_t len)
      { return _hdr.hwAddrLength = len; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint8_t ProtoAddrLength(uint8_t len)
      { return _hdr.protoAddrLength = len; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t Operation(uint16_t op)
      { return _hdr.operation = op; }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      size_t Read(const uint8_t * & p, size_t plen);
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      size_t Write(uint8_t * & p, size_t plen) const;
    
    private:
      struct __attribute__((packed)) {
        uint16_t  hwAddrFormat;
        uint16_t  protoAddrFormat;
        uint8_t   hwAddrLength;
        uint8_t   protoAddrLength;
        uint16_t  operation;
      } _hdr;
    };
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class ArpPayload
    {
    public:
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const MacAddress & SourceMac() const         { return _srcMac; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const MacAddress & SourceMac(const MacAddress & macAddr)
      { return _srcMac = macAddr; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const Ipv4Address & SourceIpv4() const       { return _srcIpv4; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const Ipv4Address & SourceIpv4(const Ipv4Address & addr)
      { return _srcIpv4 = addr; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const MacAddress & DestinationMac() const    { return _dstMac; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const MacAddress & DestinationMac(const MacAddress & macAddr)
      { return _dstMac = macAddr; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const Ipv4Address & DestinationIpv4() const  { return _dstIpv4; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const Ipv4Address & DestinationIpv4(const Ipv4Address & addr)
      { return _dstIpv4 = addr; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      size_t Read(const uint8_t * & p, size_t plen);
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      size_t Write(uint8_t * & p, size_t plen) const;
    
    private:
      MacAddress   _srcMac;
      Ipv4Address  _srcIpv4;
      MacAddress   _dstMac;
      Ipv4Address  _dstIpv4;
      
      static const size_t  k_minLength = 20;
    };
      
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class ArpPacket
    {
    public:
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const EthernetHeader & EthHdr() const  { return _ethHeader; }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      EthernetHeader & EthHdr()              { return _ethHeader; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const ArpHeader & ArpHdr() const       { return _arpHeader; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      ArpHeader & ArpHdr()                   { return _arpHeader; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      const ArpPayload & Payload() const     { return _arpPayload; }
      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      ArpPayload & Payload()                 { return _arpPayload; }
    
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      size_t Read(const uint8_t * & p, size_t plen);

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      size_t Write(uint8_t * & p, size_t plen) const;
      
    protected:
      EthernetHeader  _ethHeader;
      ArpHeader       _arpHeader;
      ArpPayload      _arpPayload;
    };
    
  }  // namespace Mcping
  
}  // namespace Dwm

#endif  // _DWMARPPACKET_HH_
