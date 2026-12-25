dist_doc_DATA  = API.md
EXTRA_DIST     = API.md Doxyfile.in libite.css
DISTCLEANFILES = libite.tag

if ENABLE_HTML
pkghtmldir     = $(docdir)/html

#
# Doxygen rules from m4/ax_prog_doxygen.m4
#
@DX_RULES@

all-local: doc

# Doxygen's search index lives in a subdirectory, so copy the tree
install-data-local:
	$(MKDIR_P) $(DESTDIR)$(pkghtmldir)
	cp -R html/. $(DESTDIR)$(pkghtmldir)/
	chmod -R u=rwX,go=rX $(DESTDIR)$(pkghtmldir)

uninstall-local:
	-rm -rf $(DESTDIR)$(pkghtmldir)

clean-local:
	-rm -rf html libite.tag

doc:  doxygen-doc
endif
