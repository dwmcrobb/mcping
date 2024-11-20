load $(shell pkg-config --variable=libdir dwmgmk)/dwm_gmk.so(dwm_gmk_setup)
$(dwm_aliasfn my,dwm_my)
$(dwm_myns mcping)
$(my mydir := $(abspath $(dir $(abspath $(lastword $(MAKEFILE_LIST))))))

# I need our class library
$(dwm_include_once $(abspath $(my mydir)/../../classes/src/Makefile))

$(dwm_setappvars mcping,mcping,.,deps,.+\.cc$$)

$(my Incs       := ${CLASSINC} ${EXTINCS})
$(my CxxFlags   := ${CXXFLAGS} ${PTHREADCXXFLAGS} $(my mcping.Incs))
$(my Compile    := $(CXX) $(my mcping.CxxFlags))

$(eval CLEANTARGETS     $(dwm_ifcwd :=,+=) $(my mcping.Clean))
$(eval DEPSTARGETS      $(dwm_ifcwd :=,+=) $(my mcping.Deps))
$(eval DISTCLEANTARGETS $(dwm_ifcwd :=,+=) $(my mcping.Deps))
$(eval TARGETS          $(dwm_ifcwd :=,+=) $(my mcping.Targets))
$(eval TARTARGETS       $(dwm_ifcwd :=,+=) ${TARDIR}/sbin/mcping)

$(dwm_include $(abspath $(my mydir)/../../Makefile.rules))

# generate dependency rule
$(eval $(dwm_cppdeps $(my mydir)/deps,\
$(my mydir),$(my mydir)/%.cc,\
${CXX} -MM ${CXXFLAGS} $(my Incs) -c $<))

#  only include dependency makefiles if target is not a 'clean' target
ifeq ("","$(dwm_rgxmatch ^(clean|distclean|cleandeps)$$,$(MAKECMDGOALS))")
$(dwm_include $(my Deps))
endif

$(my App): $(my Objs) ${CLASSLIB}
	@dwmgmk_quiet "linking $(dwm_relpwd $@)" \
	 ${CXX} -o $@ $^ ${EXTLIBS}

$(my mydir)/%.o: $(my mydir)/%.cc $(my mydir)/deps/%_deps
	@dwmgmk_quiet "compiling $(dwm_relpwd $<)" \
	 $(my mcping.Compile) -c $< -o $@

${TARDIR}/sbin/mcping: $(my mcping.mcping)
	$(INSTALL) -s -c -m 4555 $< $@
