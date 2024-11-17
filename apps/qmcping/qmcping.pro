CONFIG         += c++20 warn_off sdk_no_version_check
QMAKE_CXXFLAGS_GNUCXX11 =
QMAKE_CXXFLAGS_CXX11 =   
QMAKE_CXXFLAGS += -std=c++20 -g
# QMAKE_LINK = clang++
QMAKE_MACOSX_DEPLOYMENT_TARGET = 15.1
QMAKE_MAC_SDK.macosx.Path = /Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX15.1.sdk
QT += core gui widgets
# ICON = resources/icons/qmcrover.icns
# OUTPUT += Console
# FORMS += qmcrover.ui
DEFINES += QCUSTOMPLOT_USE_OPENGL
SOURCES += main.cc DwmMcpingTargetPlotElements.cc DwmMcpingLegendLogo.cc
INCLUDEPATH += . ../../classes/include
INCLUDEPATH += /usr/local/include/libDwm
INCLUDEPATH += /opt/local/include
INCLUDEPATH += /opt/local/libexec/boost/1.81/include
contains(INCLUDEPATH,/usr/include) {
    INCLUDEPATH -= /usr/include
}
LIBS += ../../classes/lib/libDwmMcping.a
LIBS += -Wl,-rpath /usr/local/lib -L/opt/local/lib -L/usr/local/lib -L/opt/local/libexec/boost/1.81/lib -lDwm -lbz2 -lboost_iostreams -lboost_system -lz -ltermcap -lxxhash -lssl -lcrypto -lDwmCredence -lsodium -lpcap
if(macx-*) {
  LIBS = $$replace(LIBS, boost_iostreams, boost_iostreams-mt)
  LIBS = $$replace(LIBS, boost_system, boost_system-mt)
}
# LIBS += -L/opt/local/lib -ldnet
# LIBS += -lssl -lcrypto -lpcre -lz -lbz2
# LIBS +=  -std=c++20
LIBS += -L/opt/local/lib -lQCustomPlot
