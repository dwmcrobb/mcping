CXXFLAGS     := -std=c++20 -O2
CLASSINC     := -I../include
BOOSTINC     := -I/opt/local/libexec/boost/1.81/include
INCS         := ${CLASSINC} ${BOOSTINC} -I/opt/local/include
OBJNAMES     := DwmMcpingHostPinger.o \
                DwmMcpingHostPingers.o \
                DwmMcpingIcmpEcho.o \
                DwmMcpingIcmpTimestamp.o \
                DwmMcpingIpv4Header.o \
                DwmMcpingRttData.o
OBJS         := $(OBJNAMES:%.o=../obj/%.o)

../lib/libDwmMcping.a:: ${OBJS}
	ar rv $@ $^

../obj/%.o: %.cc
	${CXX} ${CXXFLAGS} ${INCS} -c $< -o $@

clean::
	rm -f ${OBJS}
