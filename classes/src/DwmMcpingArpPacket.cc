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
//!  \file DwmMcpingArpPacket.cc
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <cstring>

#include "DwmStreamIO.hh"
#include "DwmMcpingArpPacket.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    std::istream & EthernetHeader::Read(std::istream & is)
    {
      if (StreamIO::Read(is, _dst)) {
        if (StreamIO::Read(is, _src)) {
          StreamIO::Read(is, _etherType);
        }
      }
      return is;
    }
  
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    size_t EthernetHeader::Read(const uint8_t * & p, size_t plen)
    {
      size_t  requiredLen = (_dst.StreamedLength()
                             + _src.StreamedLength()
                             + sizeof(_etherType));
      if (p && (plen >= requiredLen)) {
        memcpy(_dst.Addr().data(), p, _dst.StreamedLength());
        p += _dst.StreamedLength();
        memcpy(_src.Addr().data(), p, _src.StreamedLength());
        p += _src.StreamedLength();
        memcpy(&_etherType, p, sizeof(_etherType));
        _etherType = ntohs(_etherType);
        p += sizeof(_etherType);
        return requiredLen;
      }
      else {
        return 0;
      }
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    size_t EthernetHeader::Write(uint8_t * & p, size_t plen) const
    {
      size_t  requiredLen = (_dst.StreamedLength()
                             + _src.StreamedLength()
                             + sizeof(_etherType));
      if (p && (plen >= requiredLen)) {
        memcpy(p, _dst.Addr().data(), _dst.StreamedLength());
        p += _dst.StreamedLength();
        memcpy(p, _src.Addr().data(), _src.StreamedLength());
        p += _src.StreamedLength();
        uint16_t  et = htons(_etherType);
        memcpy(p, &et, sizeof(et));
        p += sizeof(et);
        return requiredLen;
      }
      else {
        return 0;
      }
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    size_t ArpHeader::Read(const uint8_t * & p, size_t plen)
    {
      if (p && (plen >= sizeof(_hdr))) {
        memcpy(&_hdr, p, sizeof(_hdr));
        _hdr.hwAddrFormat = ntohs(_hdr.hwAddrFormat);
        _hdr.protoAddrFormat = ntohs(_hdr.protoAddrFormat);
        _hdr.operation = ntohs(_hdr.operation);
        p += sizeof(_hdr);
        return sizeof(_hdr);
      }
      else {
        return 0;
      }
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    size_t ArpHeader::Write(uint8_t * & p, size_t plen) const
    {
      if (p && (plen >= sizeof(_hdr))) {
        auto  hdr = _hdr;
        hdr.hwAddrFormat = htons(_hdr.hwAddrFormat);
        hdr.protoAddrFormat = htons(_hdr.protoAddrFormat);
        hdr.operation = htons(_hdr.operation);
        memcpy(p, &hdr, sizeof(hdr));
        p += sizeof(_hdr);
        return sizeof(_hdr);
      }
      else {
        return 0;
      }
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    size_t ArpPayload::Read(const uint8_t * & p, size_t plen)
    {
      const auto  orig = p;
      if (p && (plen >= k_minLength)) {
        memcpy(_srcMac.Addr().data(), p, _srcMac.Addr().size());
        p += _srcMac.Addr().size();
        _srcIpv4 = Ipv4Address(*(ipv4addr_t *)p);
        p += sizeof(ipv4addr_t);
        memcpy(_dstMac.Addr().data(), p, _dstMac.Addr().size());
        p += _dstMac.Addr().size();
        _dstIpv4 = Ipv4Address(*(ipv4addr_t *)p);
        p += sizeof(ipv4addr_t);
      }
      return (p - orig);
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    size_t ArpPayload::Write(uint8_t * & p, size_t plen) const
    {
      const uint8_t  *orig = p;
      if (p && (plen >= k_minLength)) {
        memcpy(p, _srcMac.Addr().data(), _srcMac.Addr().size());
        p += _srcMac.Addr().size();
        *(ipv4addr_t *)p = _srcIpv4.Raw();
        p += sizeof(ipv4addr_t);
        memcpy(p, _dstMac.Addr().data(), _dstMac.Addr().size());
        p += _dstMac.Addr().size();
        *(ipv4addr_t *)p = _dstIpv4.Raw();
        p += sizeof(ipv4addr_t);
      }
      return (p - orig);
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    size_t ArpPacket::Read(const uint8_t * & p, size_t plen)
    {
      size_t  rc = 0;
      size_t  total = 0;
      size_t  bytesRead = _ethHeader.Read(p, plen);
      if (bytesRead) {
        total += bytesRead;
        plen -= bytesRead;
        bytesRead = _arpHeader.Read(p, plen);
        if (bytesRead) {
          total += bytesRead;
          plen -= bytesRead;
          bytesRead = _arpPayload.Read(p, plen);
          if (bytesRead) {
            total += bytesRead;
            rc = total;
          }
        }
      }
      return rc;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    size_t ArpPacket::Write(uint8_t * & p, size_t plen) const
    {
      size_t  rc = 0;
      size_t  total = 0;
      size_t  bytesWritten = _ethHeader.Write(p, plen);
      if (bytesWritten) {
        total += bytesWritten;
        plen -= bytesWritten;
        bytesWritten = _arpHeader.Write(p, plen);
        if (bytesWritten) {
          total += bytesWritten;
          plen -= bytesWritten;
          bytesWritten = _arpPayload.Write(p, plen);
          if (bytesWritten) {
            total += bytesWritten;
            rc = total;
          }
        }
      }
      return rc;
    }

  }  // namespace Mcping
  
}  // namespace Dwm
