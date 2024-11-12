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
//!  \file DwmMcpingIpv4Header.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <algorithm>

#include "DwmMcpingIpv4Header.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    std::istream & Ipv4Header::Read(std::istream & is)
    {
      std::fill(_data, _data + sizeof(_data), 0);
      if (is.read((char *)(_data), 20)) {
        if (Version() == 4) {
          std::streamsize  optsLen = HeaderLength() - 20;
          if ((optsLen >= 0) || (optsLen <= 40)) {
            if (optsLen > 0) {
              is.read((char *)_data + 20, optsLen);
            }
          }
          else {
            is.setstate(std::ios::failbit);
          }
        }
        else {
          is.setstate(std::ios::failbit);
        }
      }
      return is;
    }
            
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    std::istream & operator >> (std::istream & is, Ipv4Header & hdr)
    {
      is.read((char *)(hdr._data), 20);
      if (hdr.Version() != 4) {
        is.setstate(std::ios::failbit);
        return is;
      }
      std::streamsize  optsLen = hdr.HeaderLength() - 20;
      if ((optsLen < 0) || (optsLen > 40)) {
        is.setstate(std::ios::failbit);
        return is;
      }
      else {
        is.read((char *)hdr._data + 20, optsLen);
      }
      return is;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
