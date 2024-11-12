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
//!  \file DwmMcpingIcmpTimestamp.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

extern "C" {
  #include <sys/time.h>
}

#include "DwmMcpingIcmpTimestamp.hh"

namespace Dwm {

  namespace Mcping {

    static_assert(sizeof(IcmpTimestamp) == 12);
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    IcmpTimestamp::IcmpTimestamp(bool setNow)
    {
      if (setNow) {
        SetNow();
      }
      else {
        _ts.secs = 0;
        _ts.usecs = 0;
      }
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void IcmpTimestamp::SetNow()
    {
      struct timeval  tv;
      gettimeofday(&tv, nullptr);
      _ts.secs = tv.tv_sec;
      _ts.usecs = tv.tv_usec;
    }
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    IcmpTimestamp & IcmpTimestamp::operator -= (const IcmpTimestamp & ts)
    {
      uint64_t  v = _ts.secs;
      v *= 1000000ULL;
      v+= _ts.usecs;
      
      v -= (uint64_t)((uint64_t)ts._ts.secs * 1000000ULL);
      v -= ts._ts.usecs;
      
      _ts.secs = v / 1000000ULL;
      _ts.usecs = v % 1000000ULL;
      return(*this);
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool IcmpTimestamp::operator < (const IcmpTimestamp & ts) const
    {
      return ((_ts.secs * 1000000ULL) + _ts.usecs <
              (ts._ts.secs * 1000000ULL) + ts._ts.usecs);
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    bool IcmpTimestamp::operator == (const IcmpTimestamp & ts) const
    {
      return ((_ts.secs == ts._ts.secs) && (_ts.usecs == ts._ts.usecs));
    }
    
  }  // namespace Mcping

}  // namespace Dwm

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
Dwm::Mcping::IcmpTimestamp operator - (const Dwm::Mcping::IcmpTimestamp & ts1,
                                       const Dwm::Mcping::IcmpTimestamp & ts2)
{
  Dwm::Mcping::IcmpTimestamp  rc(ts1);
  rc -= ts2;
  return(rc);
}
