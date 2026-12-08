################################################################################
# tinyalsa-custom
################################################################################

TINYALSA_CUSTOM_VERSION = a7cd26a17fe2add2ff38d2f281ed0b919187a068
TINYALSA_CUSTOM_SITE = https://github.com/tinyalsa/tinyalsa.git
TINYALSA_CUSTOM_SITE_METHOD = git
TINYALSA_CUSTOM_LICENSE = BSD-3-Clause
TINYALSA_CUSTOM_LICENSE_FILES = NOTICE
TINYALSA_CUSTOM_INSTALL_STAGING = YES
TINYALSA_CUSTOM_CONF_OPTS = -Dutils=enabled -Ddocs=disabled -Dexamples=disabled

$(eval $(meson-package))
