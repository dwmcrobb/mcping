CXXFLAGS  := -g -O -std=c++20
CLASSINC  := -I../../classes/include
DWMINC    := -I/usr/local/include/libDwm
BOOSTINC  := -I/opt/local/libexec/boost/1.81/include
INCS      := ${CLASSINC} ${DWMINC} ${BOOSTINC} -I/opt/local/include
CLASSLIB  := ../../classes/lib/libDwmMcping.a
DWMLIBS   := $(shell pkg-config --libs libDwmCredence)

mcping: mcping.o DwmMcpingHostsWindow.o DwmMcpingColorPairs.o
	${CXX} -o $@ $^ ${CLASSLIB} ${DWMLIBS} -lncursesw

%.o: %.cc
	${CXX} ${CXXFLAGS} ${INCS} -c $< -o $@

ping: ping.o
	${CXX} -o $@ $< ${CLASSLIB} ${DWMLIBS}

