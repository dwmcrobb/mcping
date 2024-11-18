load $(shell pkg-config --variable=libdir dwmgmk)/dwm_gmk.so(dwm_gmk_setup)
$(dwm_aliasfn my,dwm_my)
$(dwm_myns mcping)
$(my mydir := $(abspath $(dir $(abspath $(lastword $(MAKEFILE_LIST))))))
$(dwm_include_once $(abspath $(my mydir)/../../classes/src/Makefile))

$(my Incs      := ${CLASSINC} ${EXTINCS})
$(my ObjNames  := mcping.o DwmMcpingColorPairs.o DwmMcpingHostsWindow.o)
$(my Objs      := $(patsubst %.o,$(my mydir)/%.o,$(my ObjNames)))
$(my ObjDeps   := $(patsubst %.o,$(my mydir)/deps/%_deps,$(my ObjNames)))
$(my Targets   := $(my mydir)/mcping)
$(my Clean     := $(my Objs) $(my Targets))

$(eval CLEANTARGETS     $(dwm_ifcwd :=,+=) $(my Clean))
$(eval DEPSTARGETS      $(dwm_ifcwd :=,+=) $(my ObjDeps))
$(eval DISTCLEANTARGETS $(dwm_ifcwd :=,+=) $(my ObjDeps))
$(eval TARGETS          $(dwm_ifcwd :=,+=) $(my Targets))
$(eval TARTARGETS       $(dwm_ifcwd :=,+=) ${TARDIR}/sbin/mcping)

$(dwm_include $(abspath $(my mydir)/../../Makefile.rules))

# generate dependency rule
$(eval $(dwm_cppdeps $(my mydir)/deps,\
$(my mydir),$(my mydir)/%.cc,\
${CXX} -MM ${CXXFLAGS} $(my Incs) -c $<))

#  only include dependency makefiles if target is not a 'clean' target
ifneq ($(MAKECMDGOALS),clean)
ifneq ($(MAKECMDGOALS),distclean)
ifneq ($(MAKECMDGOALS),cleandeps)
$(dwm_include $(my ObjDeps))
endif
endif
endif

$(my mydir)/mcping: $(my Objs) ${CLASSLIB}
	@dwmgmk_quiet "linking $(dwm_relpwd $@)" \
	 ${CXX} -o $@ $^ ${EXTLIBS}

$(my mydir)/%.o: $(my mydir)/%.cc $(my mydir)/deps/%_deps
	@dwmgmk_quiet "compiling $(dwm_relpwd $<)" \
	 ${CXX} ${CXXFLAGS} $(my mcping.Incs) -c $< -o $@

${TARDIR}/sbin/mcping: $(my mydir)/mcping
	$(INSTALL) -s -c -m 4555 $< $@
