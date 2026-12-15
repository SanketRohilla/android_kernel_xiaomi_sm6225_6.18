// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2015-2021, The Linux Foundation. All rights reserved.
 * Copyright (c) 2022, Qualcomm Innovation Center, Inc. All rights reserved.
 *
 * IPA framework interfaces merged into the IPA driver module.
 *
 * Historically these interfaces lived in a separate "ipa_fmwk" module which
 * sat between the IPA core driver and its clients.  That module is not part of
 * this build, so the dispatch layer is kept here, next to the core driver.
 */

#include <linux/ipa.h>
#include <linux/ipa_usb.h>
#include <linux/ipa_wdi3.h>
#include <linux/ipa_wigig.h>
#include <linux/ipa_eth.h>
#include <linux/ipa_fmwk.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/list.h>

#include "ipa_i.h"

/**
 * struct ipa_ready_cb_info - A list of all the registrations
 *  for an indication of IPA driver readiness
 *
 * @link: linked list link
 * @ready_cb: callback
 * @user_data: User data
 *
 */
struct ipa_ready_cb_info {
	struct list_head link;
	ipa_ready_cb ready_cb;
	void *user_data;
};

static bool ipa_fmwk_ready;
static LIST_HEAD(ipa_ready_cb_list);
static DEFINE_MUTEX(ipa_fmwk_lock);

/* client provided API tables */
static struct ipa_usb_data ipa_usb_ops;
static struct ipa_wdi3_data ipa_wdi3_ops;
static struct ipa_mhi_data ipa_mhi_ops;
static struct ipa_wigig_data ipa_wigig_ops;
static struct ipa_eth_data ipa_eth_ops;

static void ipa_trigger_ipa_ready_cbs(void)
{
	struct ipa_ready_cb_info *info;
	struct ipa_ready_cb_info *next;

	/* Call all the CBs */
	list_for_each_entry_safe(info, next, &ipa_ready_cb_list, link) {
		if (info->ready_cb)
			info->ready_cb(info->user_data);

		list_del(&info->link);
		kfree(info);
	}
}

/* registration API for IPA core module */
int ipa_fmwk_register_ipa(const struct ipa_core_data *in)
{
	(void)in;

	mutex_lock(&ipa_fmwk_lock);
	ipa_fmwk_ready = true;
	ipa_trigger_ipa_ready_cbs();
	mutex_unlock(&ipa_fmwk_lock);

	IPADBG("IPA driver is now in ready state\n");
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa);

bool ipa_is_ready(void)
{
	return ipa_fmwk_ready;
}
EXPORT_SYMBOL(ipa_is_ready);

int ipa_register_ipa_ready_cb(void (*ipa_ready_cb)(void *user_data),
	void *user_data)
{
	struct ipa_ready_cb_info *cb_info = NULL;

	mutex_lock(&ipa_fmwk_lock);
	if (ipa_fmwk_ready) {
		IPADBG("IPA driver finished initialization already\n");
		mutex_unlock(&ipa_fmwk_lock);
		return -EEXIST;
	}

	cb_info = kmalloc(sizeof(struct ipa_ready_cb_info), GFP_KERNEL);
	if (!cb_info) {
		mutex_unlock(&ipa_fmwk_lock);
		return -ENOMEM;
	}

	cb_info->ready_cb = ipa_ready_cb;
	cb_info->user_data = user_data;

	list_add_tail(&cb_info->link, &ipa_ready_cb_list);
	mutex_unlock(&ipa_fmwk_lock);

	return 0;
}
EXPORT_SYMBOL(ipa_register_ipa_ready_cb);

/* ipa core driver API wrappers */

int ipa_tx_dp(enum ipa_client_type dst, struct sk_buff *skb,
	struct ipa_tx_meta *metadata)
{
	return ipa3_tx_dp(dst, skb, metadata);
}
EXPORT_SYMBOL(ipa_tx_dp);

enum ipa_hw_type ipa_get_hw_type(void)
{
	return ipa_get_hw_type_internal();
}
EXPORT_SYMBOL(ipa_get_hw_type);

int ipa_is_vlan_mode(enum ipa_vlan_ifaces iface, bool *res)
{
	return ipa3_is_vlan_mode(iface, res);
}
EXPORT_SYMBOL(ipa_is_vlan_mode);

bool ipa_get_lan_rx_napi(void)
{
	return ipa3_get_lan_rx_napi();
}
EXPORT_SYMBOL(ipa_get_lan_rx_napi);

int ipa_dma_init(void)
{
	return ipa3_dma_init();
}
EXPORT_SYMBOL(ipa_dma_init);

int ipa_dma_enable(void)
{
	return ipa3_dma_enable();
}
EXPORT_SYMBOL(ipa_dma_enable);

int ipa_dma_disable(void)
{
	return ipa3_dma_disable();
}
EXPORT_SYMBOL(ipa_dma_disable);

int ipa_dma_sync_memcpy(u64 dest, u64 src, int len)
{
	return ipa3_dma_sync_memcpy(dest, src, len);
}
EXPORT_SYMBOL(ipa_dma_sync_memcpy);

void ipa_dma_destroy(void)
{
	ipa3_dma_destroy();
}
EXPORT_SYMBOL(ipa_dma_destroy);

int ipa_get_ep_mapping(enum ipa_client_type client)
{
	return ipa3_get_ep_mapping(client);
}
EXPORT_SYMBOL(ipa_get_ep_mapping);

int ipa_send_msg(struct ipa_msg_meta *meta, void *buff,
	ipa_msg_free_fn callback)
{
	return ipa3_send_msg(meta, buff, callback);
}
EXPORT_SYMBOL(ipa_send_msg);

int ipa_setup_sys_pipe(struct ipa_sys_connect_params *sys_in, u32 *clnt_hdl)
{
	return ipa3_setup_sys_pipe(sys_in, clnt_hdl);
}
EXPORT_SYMBOL(ipa_setup_sys_pipe);

int ipa_teardown_sys_pipe(u32 clnt_hdl)
{
	return ipa3_teardown_sys_pipe(clnt_hdl);
}
EXPORT_SYMBOL(ipa_teardown_sys_pipe);

int ipa_get_wdi_stats(struct IpaHwStatsWDIInfoData_t *stats)
{
	return ipa3_get_wdi_stats(stats);
}
EXPORT_SYMBOL(ipa_get_wdi_stats);

int ipa_uc_bw_monitor(struct ipa_wdi_bw_info *info)
{
	return ipa3_uc_bw_monitor(info);
}
EXPORT_SYMBOL(ipa_uc_bw_monitor);

int ipa_cfg_ep_ctrl(u32 clnt_hdl, const struct ipa_ep_cfg_ctrl *ep_ctrl)
{
	return ipa3_cfg_ep_ctrl(clnt_hdl, ep_ctrl);
}
EXPORT_SYMBOL(ipa_cfg_ep_ctrl);

int ipa_register_intf(const char *name,
	const struct ipa_tx_intf *tx,
	const struct ipa_rx_intf *rx)
{
	return ipa3_register_intf(name, tx, rx);
}
EXPORT_SYMBOL(ipa_register_intf);

const struct ipa_gsi_ep_config *ipa_get_gsi_ep_info(
	enum ipa_client_type client)
{
	return ipa3_get_gsi_ep_info(client);
}
EXPORT_SYMBOL(ipa_get_gsi_ep_info);

/* registration API for IPA usb module */
int ipa_fmwk_register_ipa_usb(const struct ipa_usb_data *in)
{
	ipa_usb_ops = *in;
	IPADBG("ipa_usb registered successfully\n");
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_usb);

bool ipa_usb_is_teth_prot_connected(enum ipa_usb_teth_prot usb_teth_prot)
{
	if (!ipa_usb_ops.ipa_usb_is_teth_prot_connected) {
		WARN(1, "%s was not registered on ipa_fmwk\n", __func__);
		return false;
	}

	return ipa_usb_ops.ipa_usb_is_teth_prot_connected(usb_teth_prot);
}
EXPORT_SYMBOL(ipa_usb_is_teth_prot_connected);

/* registration API for IPA wdi3 module */
int ipa_fmwk_register_ipa_wdi3(const struct ipa_wdi3_data *in)
{
	ipa_wdi3_ops = *in;
	IPADBG("ipa_wdi3 registered successfully\n");
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_wdi3);

int ipa_get_wdi_version(void)
{
	if (!ipa_wdi3_ops.ipa_get_wdi_version) {
		WARN(1, "%s was not registered on ipa_fmwk\n", __func__);
		return -EPERM;
	}

	return ipa_wdi3_ops.ipa_get_wdi_version();
}
EXPORT_SYMBOL(ipa_get_wdi_version);

bool ipa_wdi_is_tx1_used(void)
{
	if (!ipa_wdi3_ops.ipa_wdi_is_tx1_used) {
		WARN(1, "%s was not registered on ipa_fmwk\n", __func__);
		return false;
	}

	return ipa_wdi3_ops.ipa_wdi_is_tx1_used();
}
EXPORT_SYMBOL(ipa_wdi_is_tx1_used);

/* registration API for IPA mhi module */
int ipa_fmwk_register_ipa_mhi(const struct ipa_mhi_data *in)
{
	ipa_mhi_ops = *in;
	IPADBG("ipa_mhi registered successfully\n");
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_mhi);

int ipa_mhi_handle_ipa_config_req(struct ipa_config_req_msg_v01 *config_req)
{
	if (!ipa_mhi_ops.ipa_mhi_handle_ipa_config_req) {
		WARN(1, "%s was not registered on ipa_fmwk\n", __func__);
		return -EPERM;
	}

	return ipa_mhi_ops.ipa_mhi_handle_ipa_config_req(config_req);
}
EXPORT_SYMBOL(ipa_mhi_handle_ipa_config_req);

/* registration API for IPA wigig module */
int ipa_fmwk_register_ipa_wigig(const struct ipa_wigig_data *in)
{
	ipa_wigig_ops = *in;
	IPADBG("ipa_wigig registered successfully\n");
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_wigig);

bool ipa_wigig_is_smmu_enabled(void)
{
	if (!ipa_wigig_ops.ipa_wigig_is_smmu_enabled) {
		WARN(1, "%s was not registered on ipa_fmwk\n", __func__);
		return false;
	}

	return ipa_wigig_ops.ipa_wigig_is_smmu_enabled();
}
EXPORT_SYMBOL(ipa_wigig_is_smmu_enabled);

int ipa_wigig_save_regs(void)
{
	if (!ipa_wigig_ops.ipa_wigig_save_regs) {
		WARN(1, "%s was not registered on ipa_fmwk\n", __func__);
		return -EPERM;
	}

	return ipa_wigig_ops.ipa_wigig_save_regs();
}
EXPORT_SYMBOL(ipa_wigig_save_regs);

/* registration API for IPA eth module */
int ipa_fmwk_register_ipa_eth(const struct ipa_eth_data *in)
{
	ipa_eth_ops = *in;
	IPADBG("ipa_eth registered successfully\n");
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_eth);

enum ipa_client_type ipa_eth_get_ipa_client_type_from_eth_type(
	enum ipa_eth_client_type eth_client_type,
	enum ipa_eth_pipe_direction dir)
{
	if (!ipa_eth_ops.ipa_eth_get_ipa_client_type_from_eth_type) {
		WARN(1, "%s was not registered on ipa_fmwk\n", __func__);
		return (enum ipa_client_type)-EPERM;
	}

	return ipa_eth_ops.ipa_eth_get_ipa_client_type_from_eth_type(
		eth_client_type, dir);
}
EXPORT_SYMBOL(ipa_eth_get_ipa_client_type_from_eth_type);

bool ipa_eth_client_exist(
	enum ipa_eth_client_type eth_client_type, int inst_id)
{
	if (!ipa_eth_ops.ipa_eth_client_exist) {
		WARN(1, "%s was not registered on ipa_fmwk\n", __func__);
		return false;
	}

	return ipa_eth_ops.ipa_eth_client_exist(eth_client_type, inst_id);
}
EXPORT_SYMBOL(ipa_eth_client_exist);

/* registration API for IPA gsb module */
int ipa_fmwk_register_gsb(const struct ipa_gsb_data *in)
{
	(void)in;
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_gsb);

/* registration API for IPA uc offload module */
int ipa_fmwk_register_uc_offload(const struct ipa_uc_offload_data *in)
{
	(void)in;
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_uc_offload);

/* registration API for IPA qdss module */
int ipa_fmwk_register_ipa_qdss(const struct ipa_qdss_data *in)
{
	(void)in;
	return 0;
}
EXPORT_SYMBOL(ipa_fmwk_register_ipa_qdss);
