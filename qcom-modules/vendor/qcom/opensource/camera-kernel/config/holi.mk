# Settings for compiling holi camera architecture

# Localized KCONFIG settings
CONFIG_SPECTRA_ISP := y
CONFIG_SPECTRA_OPE := y
CONFIG_SPECTRA_TFE := y
CONFIG_SPECTRA_SENSOR := y
CONFIG_SPECTRA_OPLUS := n
OPLUS_FEATURE_CAMERA_COMMON := n
CONFIG_CAMERA_FLASH_PWM := n
CONFIG_LEDS_QTI_FLASH := y

# Flags to pass into C preprocessor
ccflags-y += -DCONFIG_SPECTRA_ISP=1
ccflags-y += -DCONFIG_SPECTRA_OPE=1
ccflags-y += -DCONFIG_SPECTRA_TFE=1
ccflags-y += -DCONFIG_SPECTRA_SENSOR=1
ccflags-y += -DCONFIG_LEDS_QTI_FLASH=1
