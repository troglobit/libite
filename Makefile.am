ACLOCAL_AMFLAGS     = -I m4
SUBDIRS             = src test example
doc_DATA            = README.md LICENSE ChangeLog.md
EXTRA_DIST          = README.md LICENSE ChangeLog.md

if ENABLE_DOXYGEN
SUBDIRS            += doc
.PHONY: doc
doc:
	$(MAKE) -C @top_builddir@/doc $@

## The distribution should include man pages, which are generated
dist-hook: doc
else
doc:
	@echo "Doxygen documentation (html + man) disabled, skipping ..."
endif

## Generate .deb package
package:
	@debuild -uc -us -B --lintian-opts --profile debian -i -I --show-overrides
