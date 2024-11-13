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
//!  \file DwmMcpingIcmpEcho.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

extern "C" {
  #include <arpa/inet.h>
}

#include <cstring>
#include <iostream>

#include "DwmPortability.hh"
#include "DwmMcpingIcmpEcho.hh"

namespace Dwm {

  namespace Mcping {

    using namespace std;

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    IcmpEcho::IcmpEcho()
    {
      static_assert(sizeof(_echo) == 52);
      memset(&_echo.hdr, 0, sizeof(_echo.hdr));
      _echo.data.when.Set(0, 0);
      _echo.data.data.fill(0);
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    IcmpEcho::IcmpEcho(uint16_t id, uint16_t seq,
                       const std::array<uint8_t,32> & data)
    {
      _echo.hdr.type = e_echoRequest;
      _echo.hdr.code = 0;
      _echo.hdr.id   = htons(id);
      _echo.hdr.seq  = htons(seq);
      _echo.data.when.SetNow();
      std::copy(data.cbegin(), data.cend(), _echo.data.data.begin());
      SetChecksum();
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    uint8_t IcmpEcho::Type(TypeEnum t)
    { return _echo.hdr.type = t; }
      
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    uint16_t IcmpEcho::Id(uint16_t id)
    { return _echo.hdr.id = htons(id); }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    uint16_t IcmpEcho::Sequence(uint16_t seq)
    { return _echo.hdr.seq = htons(seq); }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    IcmpTimestamp IcmpEcho::When() const
    {
      return _echo.data.when;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    IcmpTimestamp IcmpEcho::When(const IcmpTimestamp & when)
    {
      return (_echo.data.when = when);
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void IcmpEcho::SetWhenNow()
    {
      _echo.data.when = IcmpTimestamp(true);
      return;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    const array<uint8_t,32> & IcmpEcho::Data(const array<uint8_t,32> & data)
    {
      std::copy(data.cbegin(), data.cend(), _echo.data.data.begin());
      return _echo.data.data;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void IcmpEcho::SetChecksum()
    {
      _echo.hdr.checksum = 0;
      const uint16_t  *p = (const uint16_t *)&_echo;
      uint16_t  len = sizeof(_echo);
      uint32_t  sum = 0;
      while (len >= 2) {
        sum += *p++;
        len -= 2;
      }
      if (len) {
        sum += htons((uint16_t)(*_echo.data.data.rbegin()) << 8);
      }
      sum = (sum & 0xFFFF) + (sum >> 16);
      // sum += (sum >> 16);
      _echo.hdr.checksum = ~sum;
      return;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    std::istream & IcmpEcho::Read(std::istream & is)
    {
      is.read((char *)&_echo, sizeof(_echo));
      return is;
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    std::istream & operator >> (std::istream & is, IcmpEcho & echo)
    {
      is.read((char *)&echo._echo, sizeof(echo._echo));
      return is;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
