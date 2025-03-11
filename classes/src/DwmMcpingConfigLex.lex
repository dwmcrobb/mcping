%{
  //=========================================================================
  // @(#) $DwmPath$
  //=========================================================================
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
  //=========================================================================
  
  //-------------------------------------------------------------------------
  //!  \file DwmMcpingConfigLex.lex
  //!  \author Daniel W. McRobb
  //!  \brief NOT YET DOCUMENTED
  //-------------------------------------------------------------------------

  #include <string>

  #include "DwmMcpingConfig.hh"
  #include "DwmMcpingConfigParse.hh"

  extern std::string  g_configPath;

  extern "C" {
    #include <stdarg.h>

    //------------------------------------------------------------------------
    //!  
    //------------------------------------------------------------------------
    void mcpingcfg_error(const char *arg, ...)
    {
      va_list  ap;
      va_start(ap, arg);
      vfprintf(stderr, arg, ap);
      fprintf(stderr, ": '%s' at line %d of %s\n",
              yytext, yylineno, g_configPath.c_str());
      return;
    }
  }
  
%}

m_ip4octet [0-9]|[1-9][0-9]|1[0-9][0-9]|2[0-4][0-9]|25[0-5]
m_ip4addr  {m_ip4octet}\.{m_ip4octet}\.{m_ip4octet}\.{m_ip4octet}
m_ip4pfx   {m_ip4octet}(\.{m_ip4octet}){1,3}\/([89]|1[0-9]|2[0-9]|3[0-2])
m_h8       [0-9A-Fa-f]{1,2}
m_h16      [0-9A-Fa-f]{1,4}
m_ls32     {m_h16}:{m_h16}|{m_ip4addr}
m_ip6addr  ({m_h16}:){6}{m_ls32}|::({m_h16}:){5}{m_ls32}|({m_h16})?::({m_h16}:){4}{m_ls32}|(({m_h16}:){0,1}{m_h16})?::({m_h16}:){3}{m_ls32}|(({m_h16}:){0,2}{m_h16})?::({m_h16}:){2}{m_ls32}|(({m_h16}:){0,3}{m_h16})?::{m_h16}:{m_ls32}|(({m_h16}:){0,4}{m_h16})?::{m_ls32}|(({m_h16}:){0,5}{m_h16})?::{m_h16}|(({m_h16}:){0,6}{m_h16})?::
m_macaddr  ({m_h8}:){5}{m_h8}

%option prefix="mcpingcfg_"
%option stack noyywrap yylineno
%option extra-type="std::string *"

%x x_interface
%x x_intfname
%x x_network
%x x_prefix
%x x_icmp_targets
%x x_icmp_target
%x x_ethaddr
%x x_ipv4addr
%x x_ipv6addr
%x x_name

%%

<INITIAL>{
  interface[ \t]*"{"[ \t\n]*     { yy_push_state(x_interface);
                                   return INTERFACE; }
  [ \t\n]
}
<x_interface>{
  name[ \t]*":"[ \t]*            { yy_push_state(x_intfname);
                                   return INTFNAME; }
  network[ \t]*"{"[ \t\n]*       { yy_push_state(x_network);
                                   return NETWORK; }
  "}"                            { yy_pop_state(); return '}'; }
  [ \t\n]
}

<x_intfname>{
  [a-zA-Z0-9_]+    { mcpingcfg_lval.stringVal = new std::string(yytext);
                     return STRING; }
  ";"              { yy_pop_state(); return ';'; }
  [ \t\n]
}

<x_network>{
  prefix[ \t]*":"[ \t]*  { yy_push_state(x_prefix);
                           return PREFIX; }
  icmp_targets[ \t]*"["[ \t\n]*  { yy_push_state(x_icmp_targets);
                                   return ICMP_TARGETS; }
  "}"                            { yy_pop_state(); return '}'; }
  [ \t\n]
}

<x_prefix>{
  {m_ip4pfx}  { mcpingcfg_lval.stringVal = new std::string(yytext);
                return STRING; }
  ";"         { yy_pop_state(); return ';'; }
  [ \t\n]
}

<x_icmp_targets>{
  "{"   { yy_push_state(x_icmp_target); return '{'; }
  ","   { return ','; }
  "]"   { yy_pop_state(); return ']'; }
  [ \t\n]
}

<x_icmp_target>{
  ethaddr[ \t]*":"[ \t]*   { yy_push_state(x_ethaddr);
                             return ETHADDR; }
  ipv4addr[ \t]*":"[ \t]*  { yy_push_state(x_ipv4addr);
                             return IPV4ADDR; }
  name[ \t]*":"[ \t]*      { yy_push_state(x_name);
                             return NAME; }
  "}"                      { yy_pop_state(); return '}'; }
  [ \t\n]
}

<x_ethaddr>{
  {m_macaddr}   { mcpingcfg_lval.stringVal = new std::string(yytext);
                  return STRING; }
  ";"           { yy_pop_state(); return ';'; }
  [ \t\n]
}

<x_ipv4addr>{
  {m_ip4addr}  { mcpingcfg_lval.stringVal = new std::string(yytext);           
                 return STRING; }
  ";"          { yy_pop_state(); return ';'; }
  [ \t\n]
}

<x_name>{
  [a-zA-Z0-9\-\.]+  { mcpingcfg_lval.stringVal = new std::string(yytext);
                      return STRING; }
  ";"               { yy_pop_state(); return ';'; }
  [ \t\n]
}

%%


