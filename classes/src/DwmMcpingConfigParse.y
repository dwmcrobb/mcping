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
  //!  \file DwmMcpingConfigParse.y
  //!  \author Daniel W. McRobb
  //!  \brief Mcping config parser
  //-------------------------------------------------------------------------

  #include <cstdio>
  #include <string>

  extern "C" {
    typedef void * yyscan_t;
      
    extern void mcpingcfg_error(yyscan_t scanner, const char *arg, ...);
  }

  #define YYPARSE_PARAM yyscan_t scanner
  #define YYLEX_PARAM scanner

  #include "DwmMcpingConfig.hh"
  #include "DwmMcpingConfigParse.hh"
  #include "DwmMcpingConfigLex.hh"
%}

%code requires {
  typedef void* yyscan_t;
}

%code {
  int mcpingcfg_lex(MCPINGCFG_STYPE *yylvalp, yyscan_t scanner);
}

%define api.prefix {mcpingcfg_}
%define api.pure full
%param {yyscan_t scanner}

%union {
    std::string                                             *stringVal;
    Dwm::Mcping::Config::Interface                          *interfaceVal;
    Dwm::Mcping::Config::Ipv4Network                        *ip4NetworkVal;
    Dwm::Mcping::Config::Target                             *targetVal;
    std::map<Dwm::Ipv4Address,Dwm::Mcping::Config::Target>  *targetSetVal;
    Dwm::Ipv4Address                                        *ip4AddrVal;
    Dwm::Ipv4Prefix                                         *ip4PrefixVal;
    Dwm::MacAddress                                         *macAddrVal;
}


%token INTERFACE INTFNAME NETWORK PREFIX ICMP_TARGETS ETHADDR IPV4ADDR NAME
%token<stringVal> STRING

%type<ip4NetworkVal>  Network NetworkInfo
%type<targetSetVal>   IcmpTargets IcmpTargetList
%type<targetVal>      IcmpTarget IcmpTargetInfo
%type<macAddrVal>     EthAddr
%type<ip4AddrVal>     Ipv4Addr
%type<ip4PrefixVal>   NetworkPrefix
%type<stringVal>      InterfaceName Name
%type<interfaceVal>   Interface InterfaceInfo

%%

Interfaces: Interface
{
    mcpingcfg_get_extra(scanner)->Interfaces()[$1->Name()] = *$1;
    delete $1;
}
| Interfaces Interface
{
    mcpingcfg_get_extra(scanner)->Interfaces()[$2->Name()] = *$2;
    delete $2;
};

Interface: INTERFACE InterfaceInfo '}'
{
    $$ = $2;
};

InterfaceInfo: InterfaceName
{
    $$ = new Dwm::Mcping::Config::Interface();
    $$->Name(*$1);
    delete $1;
}
| Network
{
    $$ = new Dwm::Mcping::Config::Interface();
    $$->Ip4Networks()[$1->Prefix()] = *$1;
    delete $1;
}
| InterfaceInfo InterfaceName
{
    $$->Name(*$2);
    delete $2;
}
| InterfaceInfo Network
{
    $$->Ip4Networks()[$2->Prefix()] = *$2;
    delete $2;
};

InterfaceName: INTFNAME STRING ';'
{
    $$ = $2;
};

Network: NETWORK NetworkInfo '}'
{
    $$ = $2;
};

NetworkInfo: NetworkPrefix
{
    $$ = new Dwm::Mcping::Config::Ipv4Network();
    $$->Prefix(*$1);
    delete $1;
}
| IcmpTargets
{
    $$ = new Dwm::Mcping::Config::Ipv4Network();
    $$->IcmpTargets() = *$1;
    delete $1;
}
| NetworkInfo NetworkPrefix
{
    $$->Prefix(*$2);
    delete $2;
}
| NetworkInfo IcmpTargets
{
    $$->IcmpTargets() = *$2;
    delete $2;
};

NetworkPrefix: PREFIX STRING ';'
{
    $$ = new Dwm::Ipv4Prefix(*$2);
    delete $2;
};

IcmpTargets: ICMP_TARGETS IcmpTargetList ']'
{
    $$ = $2;
};

IcmpTargetList: IcmpTarget
{
    $$ = new std::map<Dwm::Ipv4Address,Dwm::Mcping::Config::Target>();
    (*$$)[$1->Ip4Addr()] = *$1;
    delete $1;
}
| IcmpTargetList ',' IcmpTarget
{
    (*$$)[$3->Ip4Addr()] = *$3;
    delete $3;
};

IcmpTarget: '{' IcmpTargetInfo '}'
{
    $$ = $2;
};

IcmpTargetInfo: EthAddr
{
    $$ = new Dwm::Mcping::Config::Target();
    $$->MacAddr(*$1);
    delete $1;
}
| Ipv4Addr
{
    $$ = new Dwm::Mcping::Config::Target();
    $$->Ip4Addr(*$1);
    delete $1;
}
| Name
{
    $$ = new Dwm::Mcping::Config::Target();
    $$->Name(*$1);
    delete $1;
}
| IcmpTargetInfo EthAddr
{
    $$->MacAddr(*$2);
    delete $2;
}
| IcmpTargetInfo Ipv4Addr
{
    $$->Ip4Addr(*$2);
    delete $2;
}
| IcmpTargetInfo Name
{
    $$->Name(*$2);
    delete $2;
};

EthAddr: ETHADDR STRING ';'
{
    $$ = new Dwm::MacAddress(*$2);
    delete $2;
};

Ipv4Addr: IPV4ADDR STRING ';'
{
    $$ = new Dwm::Ipv4Address(*$2);
    delete $2;
};

Name: NAME STRING ';'
{
    $$ = $2;
};

%%
