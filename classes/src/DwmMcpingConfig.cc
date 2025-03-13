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
        
  }  // namespace Mcping

}  // namespace Dwm
