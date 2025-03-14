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
//!  \file TestConfig.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

extern "C" {
  #include <unistd.h>
}

#include <fstream>
#include <iostream>

#include "DwmUnitAssert.hh"
#include "DwmMcpingConfig.hh"

using namespace std;
using namespace Dwm;

//----------------------------------------------------------------------------
//!  
//----------------------------------------------------------------------------
int main(int argc, char *argv[])
{
  int  rc = 1;
  
  Dwm::Mcping::Config  config;
  if (UnitAssert(config.Parse("../../etc/mcping_example.cfg"))) {
    if (UnitAssert(config.Interfaces().size() == 2)) {
      auto it = config.Interfaces().find("en0");
      if (UnitAssert(it != config.Interfaces().end())) {
        if (UnitAssert(it->second.Ip4Networks().size() == 1)) {
          auto  nit =
            it->second.Ip4Networks().find(Ipv4Prefix("192.168.168.0/24"));
          if (UnitAssert(nit != it->second.Ip4Networks().end())) {
            UnitAssert(nit->second.IcmpTargets().size() == 2);
          }
        }
      }
      it = config.Interfaces().find("en1");
      if (UnitAssert(it != config.Interfaces().end())) {
        if (UnitAssert(it->second.Ip4Networks().size() == 1)) {
          auto  nit =
            it->second.Ip4Networks().find(Ipv4Prefix("192.168.168.0/24"));
          if (UnitAssert(nit != it->second.Ip4Networks().end())) {
            UnitAssert(nit->second.IcmpTargets().size() == 1);
          }
        }
      }
    }
    string  tmpFile("./config_" + to_string(getpid()));
    ofstream  os(tmpFile);
    if (UnitAssert(os)) {
      os << config;
      os.close();
      Dwm::Mcping::Config  tmp_config;
      if (UnitAssert(tmp_config.Parse(tmpFile))) {
        UnitAssert(tmp_config == config);
      }
      std::remove(tmpFile.c_str());
    }
  }

  if (Assertions::Total().Failed()) {
    Assertions::Print(cerr, true);
  }
  else {
    cout << Assertions::Total() << " passed" << endl;
    rc = 0;
  }
  return rc;  

}
