//===========================================================================
//  Copyright (c) Daniel W. McRobb 2026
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
//!  @file DwmMcpingMcroverAlerts.cc
//!  @author Daniel W. McRobb
//!  @brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <fstream>
#include <regex>

// #include "DwmTimeValue64.hh"
#include "DwmDateTime.hh"
#include "DwmMcpingMcroverAlerts.hh"

namespace Dwm {

  namespace Mcping {

    //------------------------------------------------------------------------
    void McroverAlerts::GetAlerts()
    {
      static const std::regex
        rgx("([0-9][0-9][/][0-9][0-9] [0-9][0-9][:][0-9][0-9])"
            " ([^ ]+ )([^ ]+ )(.+)",
            std::regex::ECMAScript|std::regex::optimize);

      _alerts.clear();
      
      std::ifstream  is("/usr/local/var/mcroverAlerts");
      if (is) {
        Dwm::Mcrover::AlertBowl  alertBowl;
        if (alertBowl.Read(is)) {
          std::vector<std::pair<time_t,std::string>>  alerts;
          if (alertBowl.GetConcise(alerts)) {
            sort(alerts.begin(), alerts.end(),
                 [] (const auto & al1, const auto & al2)
                 { return (al1.first < al2.first); });
            for (const auto & al : alerts) {
              std::string  alertString =
                DateTime(TimeValue64(al.first,0)).Formatted("%m/%d %H:%M ");
              alertString += al.second;
              _alerts.push_back(alertString);
            }
          }
        }
      }
      _lastFetchTime = time((time_t *)0);
      
      return;
    }

    //------------------------------------------------------------------------
    void McroverAlerts::Draw(QNanoPainter *p, float origX, float origY,
                             float size)
    {
      if (! _alerts.empty()) {
        float  fontSize = size / _alerts.size();
        if (fontSize > 12) {
          fontSize = 12;
        }
        p->save();
        p->translate(origX, origY);
        float  x = origX, y = origY;
        for (const auto & alert : _alerts) {
          p->fillText(alert.c_str(), x, y);
          x += fontSize;
        }
        p->restore();
      }
      
      return;
    }
    
  }  // namespace Mcping

}  // namespace Dwm
