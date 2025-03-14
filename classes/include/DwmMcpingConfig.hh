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
//!  \file DwmMcpingConfig.hh
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#ifndef _DWMMCPINGCONFIG_HH_
#define _DWMMCPINGCONFIG_HH_

#include <map>
#include <set>
#include <string>

#include "DwmIpv4Prefix.hh"
#include "DwmMacAddress.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    class Config
    {
    public:
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      class Target
      {
      public:
        Target() = default;
        const MacAddress & MacAddr() const          { return _macAddr; }
        const MacAddress & MacAddr(const MacAddress & macAddr)
        { return _macAddr = macAddr; }
          
        const Ipv4Address & Ip4Addr() const         { return _ip4Addr; }
        const Ipv4Address & Ip4Addr(const Ipv4Address & ip4Addr)
        { return _ip4Addr = ip4Addr; }
          
        const std::string & Name() const            { return _name; }
        const std::string & Name(const std::string & name)
        { return _name = name; }

        bool operator < (const Target & target) const;
        bool operator == (const Target & target) const;

        friend std::ostream &
        operator << (std::ostream & os, const Target & target);
        
      private:
        MacAddress   _macAddr;
        Ipv4Address  _ip4Addr;
        std::string  _name;
      };

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      class Ipv4Network
      {
      public:
        const Ipv4Prefix & Prefix() const  { return _ip4Prefix; }
        const Ipv4Prefix & Prefix(const Ipv4Prefix & prefix)
        { return _ip4Prefix = prefix; }

        const std::map<Ipv4Address,Target> & IcmpTargets() const
        { return _icmpTargets; }
        
        std::map<Ipv4Address,Target> & IcmpTargets()  { return _icmpTargets; }

        friend std::ostream &
        operator << (std::ostream & os, const Ipv4Network & network);

        bool operator == (const Ipv4Network & network) const = default;
        
      private:
        Ipv4Prefix                    _ip4Prefix;
        std::map<Ipv4Address,Target>  _icmpTargets;
      };

      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      class Interface
      {
      public:
        const std::string & Name() const  { return _name; }
        const std::string & Name(const std::string & name)
        { return _name = name; }
        
        const std::map<Ipv4Prefix,Ipv4Network> & Ip4Networks() const
        { return _ip4Networks; }

        std::map<Ipv4Prefix,Ipv4Network> & Ip4Networks()
        { return _ip4Networks; }

        friend std::ostream &
        operator << (std::ostream & os, const Interface & interface);

        bool operator == (const Interface & intf) const = default;
        
      private:
        std::string                       _name;
        std::map<Ipv4Prefix,Ipv4Network>  _ip4Networks;
      };

      
      //----------------------------------------------------------------------
      //!  
      //----------------------------------------------------------------------
      bool Parse(const std::string & fileName);

      const std::string & FileName() const  { return _fileName; }
      
      const std::map<std::string,Interface> & Interfaces() const
      { return _interfaces; }

      std::map<std::string,Interface> & Interfaces()
      { return _interfaces; }

      friend std::ostream &
      operator << (std::ostream & os, const Config & config);

      bool operator == (const Config & config) const
      { return (_interfaces == config._interfaces); }
      
    private:
      std::string                      _fileName;
      std::map<std::string,Interface>  _interfaces;
    };
    
       
  }  // namespace Mcping

}  // namespace Dwm

#endif  // _DWMMCPINGCONFIG_HH_
