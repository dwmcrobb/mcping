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
//!  \file DwmMcpingIpv4Header.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGIPV4HEADER_HH_
#define _DWMMCPINGIPV4HEADER_HH_

#include <cstdint>
#include <iostream>
#include <boost/asio/ip/address_v4.hpp>

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  Note that boost::asio messes up the header for raw sockets.  It
    //!  changes the total length field to the length of the data beyond the
    //!  IP header, and converts it to host byte order.  This sucks, since
    //!  it means you can't use the TotalLength() member as it's intended.
    //------------------------------------------------------------------------
    class Ipv4Header
    {
    public:
      uint8_t Version() const { return (_data[0] >> 4) & 0xF; }
      uint16_t HeaderLength() const { return (uint16_t)(_data[0] & 0xF) * 4; }
      uint8_t TOS() const { return _data[1]; }
      uint16_t TotalLength() const { return AsUint16(2); }
      uint16_t ID() const { return AsUint16(4); }
      bool DF() const { return (_data[6] & 0x40) != 0; }
      bool MF() const { return (_data[6] & 0x20) != 0; }
      uint16_t FragmentOffset() const { return AsUint16(6) & 0x1FFF; }
      uint8_t TTL() const { return _data[8]; }
      uint8_t Protocol() const { return _data[9]; }
      uint16_t HeaderChecksum() const { return AsUint16(10); }
      boost::asio::ip::address_v4 SrcAddr() const { return AsV4Addr(12); }
      boost::asio::ip::address_v4 DstAddr() const { return AsV4Addr(16); }

      std::istream & Read(std::istream & is);
      
      friend std::istream & operator >> (std::istream & is, Ipv4Header & hdr);

    private:
      uint8_t  _data[60];

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      uint16_t AsUint16(size_t pos) const
      {
        return (_data[pos] << 8) + _data[pos + 1];
      }

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      boost::asio::ip::address_v4 AsV4Addr(size_t pos) const
      {
        boost::asio::ip::address_v4::bytes_type  octets = {
          { _data[pos], _data[pos+1], _data[pos+2], _data[pos+3] }
        };
        return boost::asio::ip::address_v4(octets);
      }
      
    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGIPV4HEADER_HH_
