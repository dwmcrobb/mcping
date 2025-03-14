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
//!  \file DwmMcpingConfig.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#define YYSTYPE MCPINGCFG_STYPE

#include "DwmMcpingConfig.hh"
#include "DwmMcpingConfigParse.hh"
#include "DwmMcpingConfigLex.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    std::ostream &
    operator << (std::ostream & os, const Config::Target & target)
    {
      os << "      { ethaddr: " << target._macAddr
         << "; ipv4addr: " << target._ip4Addr
         << "; name: " << target._name << "; }";
      return os;
    }

    //------------------------------------------------------------------------
    bool Config::Target::operator < (const Target & target) const
    {
      bool  rc = false;
      if (_macAddr < target._macAddr) {
        rc = true;
      }
      else if (_macAddr == target._macAddr) {
        if (_ip4Addr < target._ip4Addr) {
          rc = true;
        }
        else if (_ip4Addr == target._ip4Addr) {
          rc = (_name < target._name);
        }
      }
      return rc;
    }
        
    //------------------------------------------------------------------------
    bool Config::Target::operator == (const Target & target) const
    {
      return ((_macAddr == target._macAddr)
              && (_ip4Addr == target._ip4Addr)
              && (_name == target._name));
    }

    //------------------------------------------------------------------------
    std::ostream &                                                                
    operator << (std::ostream & os, const Config::Ipv4Network & network)
    {
      os << "  network {\n"
         << "    prefix: " << network._ip4Prefix << ";\n";
      if (! network._icmpTargets.empty()) {
        os << "    icmp_targets [\n";
        auto  it = network._icmpTargets.begin();
        os << it->second;
        ++it;
        for (; it != network._icmpTargets.end(); ++it) {
          os << ",\n" << it->second;
        }
        os << "\n    ]\n";
      }
      os << "  }\n";
      return os;
    }

    //------------------------------------------------------------------------
    std::ostream &                                                                
    operator << (std::ostream & os, const Config::Interface & interface)
    {
      os << "interface {\n  name: " << interface._name << ";\n";
      if (! interface._ip4Networks.empty()) {
        for (const auto & network : interface._ip4Networks) {
          os << network.second;
        }
      }
      os << "}\n";
      return os;
    }
    
    //------------------------------------------------------------------------
    bool Config::Parse(const std::string & fileName)
    {
      bool  rc = false;
      _fileName = fileName;
      yyscan_t  scanner;
      mcpingcfg_lex_init(&scanner);
      mcpingcfg_lex_init_extra(this, &scanner);
      FILE *mcpingcfg_in = fopen(fileName.c_str(), "r");
      if (mcpingcfg_in) {
        mcpingcfg_set_in(mcpingcfg_in, scanner);
        // g_configPath = fileName;
        rc = (0 == mcpingcfg_parse(scanner));
        fclose(mcpingcfg_in);
      }
      mcpingcfg_lex_destroy(scanner);
      return rc;
    }

    //------------------------------------------------------------------------
    std::ostream &
    operator << (std::ostream & os, const Config & config)
    {
      for (const auto & intf : config._interfaces) {
        os << intf.second << '\n';
      }
      return os;
    }

  }  // namespace Mcping

}  // namespace Dwm
