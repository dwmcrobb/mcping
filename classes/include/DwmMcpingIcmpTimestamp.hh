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
//!  \file DwmMcpingIcmpTimestamp.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGICMPTIMESTAMP_HH_
#define _DWMMCPINGICMPTIMESTAMP_HH_

#include <cstdint>

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class IcmpTimestamp
    {
    public:
      IcmpTimestamp(bool setNow = false);

      IcmpTimestamp(uint64_t secs, uint32_t usecs)
          : _ts(secs, usecs)
      {}

      void SetNow();
        
      void Set(uint64_t secs, uint32_t usecs)
      {
        _ts.secs = secs;
        _ts.usecs = usecs;
      }
      
      uint64_t Secs() const  { return _ts.secs; }
      uint32_t Usecs() const { return _ts.usecs; }

      bool operator < (const IcmpTimestamp & ts) const;
      bool operator == (const IcmpTimestamp & ts) const;
      IcmpTimestamp & operator -= (const IcmpTimestamp & ts);
      
    private:
      struct __attribute__((packed)) {
        uint64_t  secs;
        uint32_t  usecs;
      } _ts;
    };
    
      
  }  // namespace Mcping

}  // namespace Dwm

Dwm::Mcping::IcmpTimestamp operator - (const Dwm::Mcping::IcmpTimestamp & ts1,
                                       const Dwm::Mcping::IcmpTimestamp & ts2);

#endif  // _DWMMCPINGICMPTIMESTAMP_HH_
