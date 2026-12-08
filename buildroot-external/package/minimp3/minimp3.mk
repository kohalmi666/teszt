################################################################################
# minimp3
################################################################################

MINIMP3_VERSION = 48e3a085f0e1a99446b34614e1e7f17f09dc2e82
MINIMP3_SITE = https://github.com/lieff/minimp3.git
MINIMP3_SITE_METHOD = git
MINIMP3_LICENSE = CC0-1.0
MINIMP3_INSTALL_STAGING = YES

# Header-only dependency: no target binary is produced.
define MINIMP3_INSTALL_STAGING_CMDS
	$(INSTALL) -D -m 0644 $(@D)/minimp3.h $(STAGING_DIR)/usr/include/minimp3.h
endef

$(eval $(generic-package))
