%{
  #include <cstdio>

  extern "C" {
    #include <netdb.h>

    extern void mcpingcfg_error(const char *arg, ...);
    extern FILE *mcpingcfg_in;
  }
        
  #include <string>

  using namespace std;
  
  string                   g_configPath;
%}

%define api.prefix {mcpingcfg_}

%union {
    std::string  *stringVal;
}
     
%token INTERFACE INTFNAME NETWORK PREFIX ICMP_TARGETS ETHADDR IPV4ADDR NAME
%token<stringVal> STRING

%%

Interface: INTERFACE InterfaceInfo '}'
{};

InterfaceInfo: InterfaceName
{}
| Network
{}
| InterfaceInfo InterfaceName
{}
| InterfaceInfo Network
{};

InterfaceName: INTFNAME STRING ';'
{};

Network: NETWORK NetworkInfo '}'
{};

NetworkInfo: NetworkPrefix
{}
| IcmpTargets
{}
| NetworkInfo NetworkPrefix
{}
| NetworkInfo IcmpTargets
{};

NetworkPrefix: PREFIX STRING ';'
{};

IcmpTargets: ICMP_TARGETS '[' IcmpTargetList ']'
{};

IcmpTargetList: IcmpTarget
{}
| IcmpTargetList ',' IcmpTarget
{};

IcmpTarget: '{' IcmpTargetInfo '}'
{};

IcmpTargetInfo: EthAddr
{}
| Ipv4Addr
{}
| Name
{}
| IcmpTargetInfo EthAddr
{}
| IcmpTargetInfo Ipv4Addr
{}
| IcmpTargetInfo Name
{};

EthAddr: ETHADDR STRING ';'
{};

Ipv4Addr: IPV4ADDR STRING ';'
{};

Name: NAME STRING ';'
{};

%%
