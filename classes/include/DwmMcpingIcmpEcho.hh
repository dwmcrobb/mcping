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
//!  \file DwmMcpingIcmpEcho.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGICMPECHO_HH_
#define _DWMMCPINGICMPECHO_HH_

extern "C" {
  #include <sys/time.h>
  #include <sodium.h>
}

#include <array>

#include "DwmMcpingIcmpTimestamp.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class IcmpEcho
    {
    public:
      typedef enum {
        e_echoRequest = 8,
        e_echoReply   = 0
      } TypeEnum;
#if 0
      typedef struct __attribute__((packed)) {
        uint64_t  sec;
        uint32_t  usec;
      } Timestamp;
#endif 
      IcmpEcho();
      IcmpEcho(uint16_t id, uint16_t seq,
               const std::array<uint8_t,32> & data);
      
      uint8_t Type() const                          { return _echo.hdr.type; }
      uint8_t Type(TypeEnum t);
      uint8_t Code() const                          { return _echo.hdr.code; }
      uint16_t Id() const                      { return ntohs(_echo.hdr.id); }
      uint16_t Id(uint16_t id);
      uint16_t Sequence() const               { return ntohs(_echo.hdr.seq); }
      uint16_t Sequence(uint16_t seq);
      IcmpTimestamp When() const;
      IcmpTimestamp When(const IcmpTimestamp & when);
      const std::array<uint8_t,32> & Data() const  { return _echo.data.data; }
      const std::array<uint8_t,32> & Data(const std::array<uint8_t,32> & data);

      void SetWhenNow();
      void SetChecksum();

      std::istream & Read(std::istream & is);
      
      friend std::istream & operator >> (std::istream & is, IcmpEcho & echo);
      
    private:
      typedef struct __attribute__((packed)) {
        uint8_t   type;
        uint8_t   code;
        uint16_t  checksum;
        uint16_t  id;
        uint16_t  seq;
      } Header;

      typedef struct __attribute__((packed)) {
        IcmpTimestamp           when;
        std::array<uint8_t,32>  data;
      } Payload;
      
      struct __attribute__((packed)) {
        Header   hdr;
        Payload  data;
      } _echo;

    };
    
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGICMPECHO_HH_
