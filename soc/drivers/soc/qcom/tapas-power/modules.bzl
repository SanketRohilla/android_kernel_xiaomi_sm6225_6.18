def register_modules(registry):
    registry.register(
        name = "drivers/usb/typec/tcpc/tcpc-class-tapas",
        out = "tcpc_class.ko",
        config = "CONFIG_TCPC_CLASS",
        srcs = [
            "drivers/usb/typec/tcpc/pd_core.c",
            "drivers/usb/typec/tcpc/pd_dbg_info.c",
            "drivers/usb/typec/tcpc/pd_dpm_alt_mode_dc.c",
            "drivers/usb/typec/tcpc/pd_dpm_alt_mode_dp.c",
            "drivers/usb/typec/tcpc/pd_dpm_core.c",
            "drivers/usb/typec/tcpc/pd_dpm_pdo_select.c",
            "drivers/usb/typec/tcpc/pd_dpm_reaction.c",
            "drivers/usb/typec/tcpc/pd_dpm_uvdm.c",
            "drivers/usb/typec/tcpc/pd_policy_engine.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_com.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_dbg.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_dfp.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_dr.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_drs.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_prs.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_snk.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_src.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_ufp.c",
            "drivers/usb/typec/tcpc/pd_policy_engine_vcs.c",
            "drivers/usb/typec/tcpc/pd_process_evt.c",
            "drivers/usb/typec/tcpc/pd_process_evt_com.c",
            "drivers/usb/typec/tcpc/pd_process_evt_dbg.c",
            "drivers/usb/typec/tcpc/pd_process_evt_drs.c",
            "drivers/usb/typec/tcpc/pd_process_evt_prs.c",
            "drivers/usb/typec/tcpc/pd_process_evt_snk.c",
            "drivers/usb/typec/tcpc/pd_process_evt_src.c",
            "drivers/usb/typec/tcpc/pd_process_evt_tcp.c",
            "drivers/usb/typec/tcpc/pd_process_evt_vcs.c",
            "drivers/usb/typec/tcpc/pd_process_evt_vdm.c",
            "drivers/usb/typec/tcpc/rt-regmap.c",
            "drivers/usb/typec/tcpc/tcpci.c",
            "drivers/usb/typec/tcpc/tcpci_alert.c",
            "drivers/usb/typec/tcpc/tcpci_core.c",
            "drivers/usb/typec/tcpc/tcpci_dual_role.c",
            "drivers/usb/typec/tcpc/tcpci_event.c",
            "drivers/usb/typec/tcpc/tcpci_timer.c",
            "drivers/usb/typec/tcpc/tcpci_typec.c",
            "drivers/usb/typec/tcpc/tcpm.c",
        ],
        includes = [
            "drivers/usb/typec/tcpc/inc",
        ],
    )

    registry.register(
        name = "drivers/usb/typec/tcpc/rt1711h-tapas",
        out = "tcpc_rt1711h.ko",
        config = "CONFIG_TCPC_RT1711H",
        srcs = [
            "drivers/usb/typec/tcpc/tcpc_rt1711h.c",
        ],
        deps = [
            "drivers/usb/typec/tcpc/tcpc-class-tapas",
        ],
        includes = [
            "drivers/usb/typec/tcpc/inc",
        ],
    )

    registry.register(
        name = "drivers/usb/typec/tcpc/rt_pd_manager-tapas",
        out = "rt_pd_manager.ko",
        config = "CONFIG_DUAL_ROLE_USB_INTF",
        srcs = [
            "drivers/usb/typec/tcpc/rt_pd_manager.c",
        ],
        deps = [
            "drivers/usb/typec/tcpc/tcpc-class-tapas",
            "drivers/usb/typec/tcpc/rt1711h-tapas",
        ],
        includes = [
            "drivers/usb/typec/tcpc/inc",
        ],
    )

    registry.register(
        name = "drivers/usb/typec/tcpc/class-dual-role-tapas",
        out = "class-dual-role.ko",
        config = "CONFIG_DUAL_ROLE_USB_INTF",
        srcs = [
            "drivers/usb/typec/tcpc/class-dual-role.c",
        ],
        deps = [
            "drivers/usb/typec/tcpc/tcpc-class-tapas",
            "drivers/usb/typec/tcpc/rt1711h-tapas",
        ],
        includes = [
            "drivers/usb/typec/tcpc/inc",
        ],
    )

    registry.register(
        name = "drivers/usb/typec/tcpc/xm_adapter_class-tapas",
        out = "xm_adapter_class.ko",
        config = "CONFIG_DUAL_ROLE_USB_INTF",
        srcs = [
            "drivers/usb/typec/tcpc/xm_adapter_class.c",
        ],
        deps = [
            "drivers/usb/typec/tcpc/tcpc-class-tapas",
            "drivers/usb/typec/tcpc/rt1711h-tapas",
        ],
        includes = [
            "drivers/usb/typec/tcpc/inc",
        ],
    )

    registry.register(
        name = "drivers/usb/typec/tcpc/xm_pd_adapter-tapas",
        out = "xm_pd_adapter.ko",
        config = "CONFIG_DUAL_ROLE_USB_INTF",
        srcs = [
            "drivers/usb/typec/tcpc/xm_pd_adapter.c",
        ],
        deps = [
            "drivers/usb/typec/tcpc/tcpc-class-tapas",
            "drivers/usb/typec/tcpc/rt1711h-tapas",
        ],
        includes = [
            "drivers/usb/typec/tcpc/inc",
        ],
    )

    registry.register(
        name = "drivers/power/supply/qcom-pmic-voter-tapas",
        out = "qcom-pmic-voter.ko",
        config = "CONFIG_QCOM_PMIC_VOTER",
        srcs = [
            "drivers/power/supply/nopmi/qcom-pmic-voter.c",
        ],
    )

    registry.register(
        name = "drivers/power/supply/bq2589x-tapas",
        out = "bq2589x_charger.ko",
        config = "CONFIG_BQ2589X_CHARGER",
        srcs = [
            "drivers/power/supply/nopmi/bq2589x_charger.c",
        ],
        deps = [
            "drivers/power/supply/qcom-pmic-voter-tapas",
            "drivers/usb/typec/tcpc/tcpc-class-tapas",
        ],
    )

    registry.register(
        name = "drivers/power/supply/sc8551-tapas",
        out = "sc8551_charger.ko",
        config = "CONFIG_CHARGER_SC8551",
        srcs = [
            "drivers/power/supply/nopmi/sc8551_charger.c",
        ],
        deps = [
            "drivers/power/supply/qcom-pmic-voter-tapas",
        ],
    )

    registry.register(
        name = "drivers/power/supply/sm5602-tapas",
        out = "sm5602_fg.ko",
        config = "CONFIG_FG_SM5602",
        srcs = [
            "drivers/power/supply/nopmi/sm5602_fg.c",
        ],
    )

    registry.register(
        name = "drivers/power/supply/ln8000-tapas",
        out = "ln8000_charger.ko",
        config = "CONFIG_LN8000_CHARGER",
        srcs = [
            "drivers/power/supply/nopmi/ln8000_charger.c",
        ],
        deps = [
            "drivers/power/supply/qcom-pmic-voter-tapas",
        ],
    )

    registry.register(
        name = "drivers/power/supply/onewire-gpio-tapas",
        out = "onewire_gpio.ko",
        config = "CONFIG_ONEWIRE_GPIO",
        srcs = [
            "drivers/power/supply/battery_secret/onewire_gpio.c",
        ],
    )

    registry.register(
        name = "drivers/power/supply/ds28e16-tapas",
        out = "batt-ds28e16.ko",
        config = "CONFIG_BATT_VERIFY_BY_DS28E16",
        srcs = [
            "drivers/power/supply/battery_secret/ucl_sha3.c",
            "drivers/power/supply/battery_secret/sha384_software.c",
            "drivers/power/supply/battery_secret/ds28e16.c",
        ],
        deps = [
            "drivers/power/supply/onewire-gpio-tapas",
        ],
    )

    registry.register(
        name = "drivers/power/supply/nopmi-chg-tapas",
        out = "nopmi-chg.ko",
        config = "CONFIG_NOPMI_CHARGER",
        srcs = [
            "drivers/power/supply/nopmi_chg.c",
            "drivers/power/supply/nopmi_chg_jeita.c",
            "drivers/power/supply/nopmi_chg_common.c",
        ],
        deps = [
            "drivers/power/supply/qcom-pmic-voter-tapas",
            "drivers/power/supply/bq2589x-tapas",
            "drivers/power/supply/sm5602-tapas",
            "drivers/usb/typec/tcpc/tcpc-class-tapas",
        ],
    )

    registry.register(
        name = "drivers/power/supply/pd-policy-tapas",
        out = "pd_policy_manager.ko",
        config = "CONFIG_CHARGER_PD_POLICY",
        srcs = [
            "drivers/power/supply/pd_policy_manager.c",
        ],
        deps = [
            "drivers/power/supply/nopmi-chg-tapas",
            "drivers/power/supply/sc8551-tapas",
            "drivers/usb/typec/tcpc/rt1711h-tapas",
        ],
    )
