def register_modules(registry):
    registry.register(
        name = "drivers/thermal/qcom/lmh_cpu_vdd_cdev-tapas",
        out = "lmh_cpu_vdd_cdev.ko",
        config = "CONFIG_TAPAS_LMH_CPU_VDD_CDEV",
        srcs = ["drivers/thermal/qcom/lmh_cpu_vdd_cdev.c"],
    )
    registry.register(
        name = "drivers/thermal/qcom/cx_ipeak_cdev-tapas",
        out = "cx_ipeak_cdev.ko",
        config = "CONFIG_TAPAS_CX_IPEAK_CDEV",
        srcs = ["drivers/thermal/qcom/cx_ipeak_cdev.c"],
    )
    registry.register(
        name = "drivers/thermal/qcom/regulator_cdev-tapas",
        out = "regulator_cdev.ko",
        config = "CONFIG_TAPAS_REGULATOR_CDEV",
        srcs = ["drivers/thermal/qcom/regulator_cdev.c"],
    )
    registry.register(
        name = "drivers/thermal/qcom/rpm_smd_cooling_device-tapas",
        out = "rpm_smd_cooling_device.ko",
        config = "CONFIG_TAPAS_RPM_SMD_COOLING",
        srcs = ["drivers/thermal/qcom/rpm_smd_cooling_device.c"],
        deps = ["drivers/rpmsg/rpm-smd-tapas"],
    )
    registry.register(
        name = "drivers/thermal/qcom/qti_qmi_sensor-tapas",
        out = "qti_qmi_sensor.ko",
        config = "CONFIG_TAPAS_QMI_THERMAL_SENSOR",
        srcs = [
            "drivers/thermal/qcom/thermal_sensor_service_v01.c",
            "drivers/thermal/qcom/thermal_sensor_service_v01.h",
            "drivers/thermal/qcom/qmi_sensors.c",
            "drivers/thermal/qcom/qmi_sensors.h",
        ],
        deps = ["drivers/soc/qcom/qmi_helpers"],
    )
    registry.register(
        name = "drivers/thermal/mi_thermal_interface-tapas",
        out = "mi_thermal_interface.ko",
        config = "CONFIG_TAPAS_MI_THERMAL_INTERFACE",
        srcs = ["drivers/thermal/mi_thermal_interface.c"],
        deps = ["drivers/soc/qcom/panel_event_notifier"],
    )
    registry.register(
        name = "drivers/cpufreq/cpumaxfreq-tapas",
        out = "cpumaxfreq.ko",
        config = "CONFIG_TAPAS_CPUMAXFREQ",
        srcs = ["drivers/cpufreq/cpumaxfreq.c"],
    )
    registry.register(
        name = "drivers/soc/qcom/cx_ipeak-tapas",
        out = "cx_ipeak.ko",
        config = "CONFIG_QCOM_CX_IPEAK",
        srcs = ["drivers/soc/qcom/cx_ipeak.c", "include/soc/qcom/cx_ipeak.h"],
    )
    registry.register(
        name = "drivers/soc/qcom/cdsp-loader-tapas",
        out = "cdsp-loader.ko",
        config = "CONFIG_TAPAS_CDSP_LOADER",
        srcs = ["drivers/soc/qcom/qdsp6v2/cdsp-loader.c"],
        deps = ["drivers/remoteproc/qcom_q6v5_pas"],
    )
    registry.register(
        name = "drivers/soc/qcom/rpm-smd-debug-tapas",
        out = "rpm-smd-debug.ko",
        config = "CONFIG_TAPAS_RPM_SMD_DEBUG",
        srcs = ["drivers/soc/qcom/rpm-smd-debug.c"],
        deps = ["drivers/rpmsg/rpm-smd-tapas"],
    )
    registry.register(
        name = "drivers/soc/qcom/rpm-master-stat-tapas",
        out = "rpm_master_stat.ko",
        config = "CONFIG_TAPAS_RPM_MASTER_STAT",
        srcs = ["drivers/soc/qcom/rpm_master_stat.c"],
    )
    registry.register(
        name = "drivers/soc/qcom/serial-num-tapas",
        out = "serial_num.ko",
        config = "CONFIG_TAPAS_SERIAL_NUM",
        srcs = ["drivers/soc/qcom/serial_num.c"],
    )
