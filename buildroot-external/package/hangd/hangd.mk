################################################################################
# hangd
################################################################################

HANGD_VERSION = 0.5.1
HANGD_SITE = $(BR2_EXTERNAL_TESZT_PATH)/../external/hangd
HANGD_SITE_METHOD = local
HANGD_LICENSE = Unknown (no license file in source tree)
HANGD_DEPENDENCIES = tinyalsa-custom minimp3 mbedtls

# Compile against the Buildroot target compiler and staging sysroot.
define HANGD_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		-I$(STAGING_DIR)/usr/include \
		-o $(@D)/hangd $(@D)/hangd.c \
		-ltinyalsa -lmbedtls -lmbedx509 -lmbedcrypto -pthread -lm
endef

define HANGD_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/hangd $(TARGET_DIR)/usr/bin/hangd
endef

$(eval $(generic-package))
