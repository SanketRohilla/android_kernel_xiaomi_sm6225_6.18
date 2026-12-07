def register_modules(registry):
    registry.register(
        name = "drivers/rpmsg/rpm-smd-tapas",
        out = "rpm-smd.ko",
        config = "CONFIG_TAPAS_RPM_SMD",
        srcs = [
            "drivers/rpmsg/rpm-smd.c",
            "include/soc/qcom/rpm-smd.h",
            "include/soc/qcom/rpm-notifier.h",
            "include/trace/events/trace_rpm_smd.h",
        ],
        deps = [
            "drivers/irqchip/qcom-mpm-khaje",
        ],
    )

    registry.register(
        name = "drivers/clk/qcom/clk-smd-rpm-tapas",
        out = "clk-smd-rpm.ko",
        config = "CONFIG_TAPAS_CLK_SMD_RPM",
        srcs = [
            "drivers/clk/qcom/clk-smd-rpm.c",
        ],
        deps = [
            "drivers/rpmsg/rpm-smd-tapas",
        ],
    )

    registry.register(
        name = "drivers/rpmsg/qcom-glink-rpm-tapas",
        out = "qcom_glink_rpm.ko",
        config = "CONFIG_TAPAS_GLINK_RPM",
        srcs = [
            "drivers/rpmsg/qcom_glink_rpm.c",
            "drivers/rpmsg/qcom_glink_native.h",
            "drivers/rpmsg/rpmsg_internal.h",
        ],
        deps = [
            "drivers/rpmsg/qcom_glink",
        ],
    )

    registry.register(
        name = "drivers/regulator/rpm-smd-regulator-tapas",
        out = "rpm-smd-regulator.ko",
        config = "CONFIG_TAPAS_RPM_SMD_REGULATOR",
        srcs = [
            "drivers/regulator/rpm-smd-regulator.c",
            "include/linux/regulator/rpm-smd-regulator.h",
        ],
        deps = [
            "drivers/rpmsg/rpm-smd-tapas",
            "drivers/regulator/proxy-consumer",
            "drivers/regulator/debug-regulator",
        ],
    )

    registry.register(
        name = "drivers/interconnect/qcom/qnoc-qos-rpm-tapas",
        out = "qnoc-qos-rpm.ko",
        config = "CONFIG_TAPAS_BENGAL_QOS_RPM",
        srcs = [
            "drivers/interconnect/qcom/qnoc-qos-rpm.c",
            "drivers/interconnect/qcom/qnoc-qos-rpm.h",
        ],
    )

    registry.register(
        name = "drivers/interconnect/qcom/icc-rpm-tapas",
        out = "icc-rpm.ko",
        config = "CONFIG_TAPAS_BENGAL_ICC_RPM",
        srcs = [
            "drivers/interconnect/qcom/icc-rpm.c",
            "drivers/interconnect/qcom/icc-rpm.h",
        ],
        deps = [
            "drivers/rpmsg/rpm-smd-tapas",
            "drivers/interconnect/qcom/qnoc-qos-rpm-tapas",
        ],
    )

    registry.register(
        name = "drivers/interconnect/qcom/qnoc-bengal-tapas",
        out = "qnoc-bengal.ko",
        config = "CONFIG_TAPAS_BENGAL_INTERCONNECT",
        srcs = [
            "drivers/interconnect/qcom/bengal.c",
            "drivers/interconnect/qcom/rpm-ids.h",
            "include/dt-bindings/interconnect/qcom,bengal.h",
        ],
        deps = [
            "drivers/clk/qcom/clk-smd-rpm-tapas",
            "drivers/interconnect/qcom/icc-rpm-tapas",
            "drivers/interconnect/qcom/qnoc-qos-rpm-tapas",
        ],
    )
