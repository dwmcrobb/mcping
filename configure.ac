AC_INIT([mcping],[m4_esyscmd_s(./getvers.sh -v)],[dwmcrobb@me.com],[mcping],[http://www.mcplex.net])
AC_PREFIX_DEFAULT(/usr/local)

AC_PROG_CC
AC_PROG_CXX
AC_CANONICAL_TARGET

LT_INIT([])

dnl  ###  Read some generally useful macros.
builtin(include, ./dwm.m4)  dnl
builtin(include, ax_check_compile_flag.m4) dnl

dnl  Set variables for building shared library
DWM_SET_CXX_SHARED_FLAGS

dnl  Set variables for pthreads
DWM_SET_PTHREADFLAGS

OSLIBS=""
LIBTOOL="libtool"
LIBDNET=""

case $host_os in
  freebsd1[[01234]]*)
    CXXFLAGS="-O2"
    LDFLAGS=""
    ;;
  linux*)
    CXXFLAGS="-O2"
    DEBARCH=`dpkg --print-architecture`
    AC_SUBST(DEBARCH)
    LIBDNET="-ldumbnet"
    ;;
  darwin*)
    CC="clang++"
    CXX="clang++"
    CXXFLAGS="${CXXFLAGS} -stdlib=libc++"
    LDFLAGS="${LDFLAGS} -g -O2 -stdlib=libc++"
    LIBTOOL="glibtool"
    LIBDNET="-L/opt/local/lib -ldnet"
    ;;
esac
AC_SUBST(LIBTOOL)
AC_SUBST(LIBDNET)

echo "host_os ${host_os}"

DWM_REQUIRES_DWMPKG(dwmgmk,0.0.0)
DWM_REQUIRES_DWMPKG(libDwm,0.9.22)
DWM_REQUIRES_DWMPKG(DwmDns,0.2.10)
DWM_REQUIRES_DWMPKG(mclog,0.0.14)
DWM_REQUIRES_DWMPKG(mcrover,0.1.27)

dnl  Check for C++20
DWM_CHECK_CPLUSPLUS_20

dnl  Check for packages with pkg-config.  These will set PC_PKGS to a
dnl  space-separated list for pkg-config queries.
DWM_CHECK_STD_FORMAT
if [[ ${DWM_HAVE_STD_FORMAT} -eq 0 ]]; then
  DWM_CHECK_PKG(fmt)
  DWM_CHECK_LIBFMT
fi

DWM_CHECK_PKG(libsodium)
DWM_CHECK_PKG(ncursesw)
DWM_CHECK_PKG(mcrover)
DWM_CHECK_PKG(mclog)
DWM_CHECK_PKG(DwmDns)
dnl DWM_CHECK_PKG(libDwm)
AC_SUBST(PC_REQ_PKGS)

PKG_EXTINCS=`pkg-config --cflags-only-I ${PC_PKGS}`
PKG_EXTLIBS=`pkg-config --libs ${PC_PKGS}`

EXTINCS=`dwmgmk_uniqleft ${PKG_EXTINCS} ${EXTINCS}`
dnl EXTLIBS=`dwmgmk_uniqleft ${PKG_EXTLIBS} ${EXTLIBS}`
EXTLIBS="${PKG_EXTLIBS} ${EXTLIBS}"

AC_SUBST(EXTINCS)
AC_SUBST(EXTLIBS)
AC_SUBST(LDFLAGS)
AC_SUBST(OSLIBS)
AC_SUBST(PKG_EXTINCS)
AC_SUBST(PKG_EXTLIBS)

DWM_REQUIRES_DWMPKG(libDwm,0.9.22)

PKG_CFLAGS=`dwmgmk_uniqleft ${PTHREADCXXFLAGS} ${EXTINCS}`
AC_SUBST(PKG_CFLAGS)

DWM_SET_PKGVARS(mcping,[mcping-0.0.0])
DWM_GET_TAG([mcping])

AC_SUBST(CXXFLAGS)

AC_CONFIG_FILES([Makefile.vars apps/polar/polar.pro packaging/debcontrol packaging/fbsd_manifest])
AC_OUTPUT
