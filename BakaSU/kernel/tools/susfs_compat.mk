# susfs selinux_hide feature
# old susfs won't have this manual hook
# and nongki 4.14- can't use simonpunk's hook for that
# check it, when there doesn't have, fallback to auto hook
ifeq ($(shell grep -q "ksu_selinux_hide_running" $(srctree)/security/selinux/hooks.c; echo $$?),0)
  $(info -- $(REPO_NAME)/susfs_feature_check: selinux_hide manual hook found)
  ccflags-y += -DKSU_COMPAT_HAS_SUSFS_FEATURE_SELINUX_HIDE
endif

# susfs's dev branch currently using post_execve_hook
# but in other branch, it still direcctly call ksu_install_su_fd
# to avoid install su fd repeatedly
ifeq ($(shell grep -q "ksu_install_su_fd" $(srctree)/fs/exec.c; echo $$?),0)
$(info -- $(REPO_NAME)/compat: ksu_install_su_fd direct call found)
ccflags-y += -DKSU_COMPAT_HAS_SUSFS_INSTALL_SU_FD_DIRECT_CALL
endif

ifeq ($(shell grep -rq "CMD_SUSFS_SET_SUS_PATH_UID_FILTER" $(srctree)/include/linux/susfs_def.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: susfs sus_path uid filter found)
ccflags-y += -DKSU_COMPAT_HAS_SUSFS_SUS_PATH_UID_FILTER
endif

ifeq ($(shell grep -rq "CMD_SUSFS_SET_PRIORITY_UID_FILTER" $(srctree)/include/linux/susfs_def.h 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: susfs priority uid filter found)
ccflags-y += -DKSU_COMPAT_HAS_SUSFS_PRIORITY_UID_FILTER
endif

ifeq ($(shell grep -rq "susfs_add_sus_type" $(srctree)/include/linux/susfs.h $(srctree)/fs/susfs.c $(srctree)/security/selinux/ 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: susfs_add_sus_type found)
ccflags-y += -DKSU_COMPAT_HAS_SUSFS_ADD_SUS_TYPE
endif

ifeq ($(shell grep -rq "susfs_add_sus_avd_allowed_by_type" $(srctree)/include/linux/susfs.h $(srctree)/fs/susfs.c $(srctree)/security/selinux/ 2>/dev/null; echo $$?),0)
$(info -- $(REPO_NAME)/compat: susfs_add_sus_avd_allowed_by_type found)
ccflags-y += -DKSU_COMPAT_HAS_SUSFS_ADD_SUS_AVD_ALLOWED_BY_TYPE
endif
