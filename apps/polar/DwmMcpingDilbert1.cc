//===========================================================================
//  Copyright (c) Daniel W. McRobb 2020, 2025, 2026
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
//!  \file DwmMcpingDilbert1.cc
//!  \author Daniel W. McRobb
//!  \brief NOT YET DOCUMENTED
//---------------------------------------------------------------------------

#include <algorithm>
#include <vector>
#include <unordered_map>

#include "DwmMcpingDilbert1.hh"

namespace Dwm {

  namespace Mcping {

    using namespace std;
    
    static const vector<string>  g_dilbert1 = {
      R"(                          .s*"*s+.)",
      R"(                          $;    `*b. .ss.)",
      R"(                          `Ts.    `TP' `T..ss.)",
      R"(                            `*b         $P  `T_,+.)",
      R"(                             d'              :P'`$.)",
      R"(                            d'                   :Ts.)",
      R"(                           d'                   '  `*Ts.)",
      R"(                          d'                          `$;)",
      R"(                         d'                       .bs+sP)",
      R"(                        d'                        $)",
      R"(                       d'                        :;)",
      R"(                 s**s.d'                         $)",
      R"(                d'.s $+_    .+s*s.              :;)",
      R"(               d'dP d' `*+,d*'   `b             $)",
      R"(              d'dP d'     d'     .P.s*s.       :;)",
      R"(              T.  d'      $     .Pd'   `b      $)",
      R"(               `*d'       T.   .Pd'     $     :;)",
      R"(                d'         `*sP' $     .P     $)",
      R"(               d'         .+     T.   .P"*+. :;_)",
      R"(              d'         d'      `*sP'     `^$P*s.)",
      R"(             d'         :$        :         :; s`T)",
      R"(            d'          :$        $         $ :P.P)",
      R"(           d'            `Ts._  _.P        :;:P.P)",
      R"(_        .d;               `"*TsP'         $;'.P)",
      R"(^Ts._   d'`Tb.                            :;TsP)",
      R"( :P"*Tsd;   `*Tb.                         $)",
      R"(.P     Ts.     `*Tb.                     :;)",
      R"(P       `Ts.      `*Tb.                  $)",
      R"(          `Ts.       `$Tb._             :;)",
      R"(b           `Ts.    .d$$$$$$$g+._       $)",
      R"($b            `Ts..dP'T$$$$$  `"*^Tbs+sd;)",
      R"($P*.            `TP'b  `T$$$           :b)",
      R"(P   $.             d$.  JTd$          _.sP+.)",
      R"(     $$._         d$$$sP*' $bss++ssdP*'  `*Ts._)",
      R"(     $$$$Ts._  _.d$$$$$b                     `*Tbs.)",
      R"(     $$$$$$$$T^*' `T$$$P                         `*b)",
      R"(     :$$$$$$$       T$P                            $)",
      R"(     :$$$$$$$       :P                             $)",
      R"(      $$$$$$$b     .P                              $)"
    };

    static const vector<string>  g_dilbertmask1 = {
      R"(                          ffffffff)",
      R"(                          ff    ffff ffff)",
      R"(                          ffff    ffff fffffff)",
      R"(                            fff         ff  ffffff)",
      R"(                             ff              ffffff)",
      R"(                            ff                   ffff)",
      R"(                           ff                   f  fffff)",
      R"(                          ff                          fff)",
      R"(                         ff                       ffffff)",
      R"(                        ff                        f)",
      R"(                       ff                        ff)",
      R"(                 fffffff                         f)",
      R"(                ffff ggg    gggggg              ff)",
      R"(               ffff ff ggggggg   gg             f)",
      R"(              ffff ff     gg     ggggggg       ff)",
      R"(              ff  ff      g     gggg   gg      f)",
      R"(               ffff       gg   gggg     g     ff)",
      R"(                ff         ggggg g     gg     f)",
      R"(               ff         ff     gg   gggggg fff)",
      R"(              ff         ff      ggggg     gggffff)",
      R"(             ff         ff        f         ff fff)",
      R"(            ff          ff        f         f ffff)",
      R"(           ff            fffff  fff        ffffff)",
      R"(s        sss               fffffff         fffff)",
      R"(sssss   ssssss                            fffff)",
      R"( ttssssss   sssss                         f)",
      R"(tt     sss     sssss                     ff)",
      R"(t       ssss      sssss                  f)",
      R"(          ssss       ssssss             ff)",
      R"(t           ssss    sstttttssssss       f)",
      R"(tt            ssssssssttttts  sssssssssss)",
      R"(tttt            sssst  tttts           ss)",
      R"(t   tt             ttt  ttts          ssssss)",
      R"(     tttt         tttttttt ssssssssssss  ssssss)",
      R"(     tttttttt  ttttttttt                     ssssss)",
      R"(     tttttttttttt tttttt                         sss)",
      R"(     tttttttt       ttt                            s)",
      R"(     tttttttt       tt                             s)",
      R"(      tttttttt     tt                              s)"
    };
    
    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    int Dilbert1::Width() const
    {
      return max_element(g_dilbert1.begin(), g_dilbert1.end(),
                         [] (const string & a, const string & b)
                         { return (a.size() < b.size()); })->size();
    }

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    int Dilbert1::Height() const
    {
      return g_dilbert1.size();
    }

    static std::string GetStringOfColor(char color, const std::string & str,
                                        const std::string & mask)
    {
      std::string  rc;
      size_t  strSize = str.size();
      if (strSize >= mask.size()) {
        size_t  lastPos = mask.find_last_of(color);
        if (lastPos != string::npos) {
          for (size_t i = 0; i <= lastPos; ++i) {
            if (mask[i] == color) {
              rc += str[i];
            }
            else {
              rc += ' ';
            }
          }
        }
      }
      return rc;
    }
    
    //------------------------------------------------------------------------
    void Dilbert1::MakeMasked()
    {
      static const unordered_map<char,QNanoColor>  colors = {
        { 'f', QNanoColor(255,231,186,255) },
        { 'g', QNanoColor(0,255,255,255) },
        { 's', QNanoColor(255,255,255,255) },
        { 't', QNanoColor(255,0,0,255) }
      };
      
      for (const auto color : colors) {
        for (size_t ln = 0; ln < g_dilbert1.size(); ++ln) {
          _masked[color.second].push_back(QString::fromStdString(GetStringOfColor(color.first, g_dilbert1[ln], g_dilbertmask1[ln])));
        }
      }
      return;
    }
    
    //------------------------------------------------------------------------
    void Dilbert1::Draw(QNanoPainter *p, float origX, float origY,
                        float size)
    {
      if (_masked.empty()) {
        MakeMasked();
      }
      
      static const unordered_map<char,QNanoColor>  colors = {
        { 'f', QNanoColor(255,231,186,255) },
        { 'g', QNanoColor(0,255,255,255) },
        { 's', QNanoColor(255,255,255,255) },
        { 't', QNanoColor(255,0,0,255) }
      };
      float fontSize = size / g_dilbert1.size();
      _font.setPixelSize(fontSize);
      
      p->save();
      p->translate(origX, origY + fontSize);
      p->setFont(_font);
      for (const auto & colorStrings : _masked) {
        p->setFillStyle(colorStrings.first);
        size_t  ln = 0;
        for (const auto & colorString : colorStrings.second) {
          if (! colorString.isEmpty()) {
            p->fillText(colorString, 0, ln * fontSize);
          }
          ++ln;
        }
      }
      p->restore();
      return;
    }
          
  }  // namespace Mcping

}  // namespace Dwm
