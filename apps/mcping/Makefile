CXXFLAGS  := -g -O2 -std=c++20
CLASSINC  := -I../../classes/include
DWMINC    := -I/usr/local/include/libDwm
BOOSTINC  := -I/opt/local/libexec/boost/1.81/include
INCS      := ${CLASSINC} ${DWMINC} ${BOOSTINC} -I/opt/local/include
CLASSLIB  := ../../classes/lib/libDwmMcping.a
DWMLIBS   := $(shell pkg-config --libs libDwmCredence)

mcping: mcping.o
	${CXX} -o $@ $< ${CLASSLIB} ${DWMLIBS}

mcping.o: mcping.cc
	${CXX} ${CXXFLAGS} ${INCS} -c $< -o $@

ping: ping.o
	${CXX} -o $@ $< ${CLASSLIB} ${DWMLIBS}

ping.o: ping.cc
	${CXX} ${CXXFLAGS} ${INCS} -c $< -o $@
