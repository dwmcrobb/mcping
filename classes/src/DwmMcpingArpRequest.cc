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
//!  \file DwmMcpingArpRequest.cc
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include "DwmMcpingArpRequest.hh"

namespace Dwm {

  namespace Mcping {
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    ArpRequest::ArpRequest(const LocalInterface & intf,
                           const Ipv4Address & addr, const MacAddress & dst)
    {
      _ethHeader.Destination(dst);
      _ethHeader.Source(intf.MacAddr());
      _ethHeader.EtherType(0x0806);
      _arpHeader.HardwareAddrFormat(1);
      _arpHeader.ProtoAddrFormat(0x0800);
      _arpHeader.HardwareAddrLength(6);
      _arpHeader.ProtoAddrLength(4);
      _arpHeader.Operation(1);
      _arpPayload.SourceMac(intf.MacAddr());
      _arpPayload.SourceIpv4(intf.Addr());
      _arpPayload.DestinationMac(Dwm::MacAddress("00:00:00:00:00:00"));
      _arpPayload.DestinationIpv4(addr);
    }

  }  // namespace Mcping
    
}  // namespace Dwm
