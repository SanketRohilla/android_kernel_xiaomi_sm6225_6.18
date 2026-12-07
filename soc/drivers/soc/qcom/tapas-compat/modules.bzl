def register_modules(registry):
    registry.register(
        name = "drivers/soc/qcom/tapas-compat/mi_memory",
        out = "mi_memory.ko",
        config = "CONFIG_TAPAS_MI_MEMORY",
        srcs = [
            "drivers/soc/qcom/tapas-compat/mi_memory.c",
        ],
    )

    registry.register(
        name = "drivers/soc/qcom/tapas-compat/perf_helper",
        out = "perf_helper.ko",
        config = "CONFIG_TAPAS_PERF_HELPER",
        srcs = [
            "drivers/soc/qcom/tapas-compat/perf_helper.c",
        ],
    )

    registry.register(
        name = "drivers/soc/qcom/tapas-compat/simtray",
        out = "simtray.ko",
        config = "CONFIG_TAPAS_SIMTRAY",
        srcs = [
            "drivers/soc/qcom/tapas-compat/simtray.c",
        ],
    )

    registry.register(
        name = "drivers/soc/qcom/tapas-compat/ant_check",
        out = "ant_check.ko",
        config = "CONFIG_TAPAS_ANT_CHECK",
        srcs = [
            "drivers/soc/qcom/tapas-compat/ant_check.c",
        ],
    )

    registry.register(
        name = "drivers/soc/qcom/tapas-compat/ant_check_div",
        out = "ant_check_div.ko",
        config = "CONFIG_TAPAS_ANT_CHECK_DIV",
        srcs = [
            "drivers/soc/qcom/tapas-compat/ant_check_div.c",
        ],
    )
