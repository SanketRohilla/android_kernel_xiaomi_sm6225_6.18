#ifndef _MSM_HW_FENCE_H_
#define _MSM_HW_FENCE_H_

#include <linux/types.h>
#include <linux/err.h>
#include <linux/dma-fence.h>
#include <dt-bindings/mailbox/qcom-ipcc.h>

#ifndef IPCC_CLIENT_GPU
#define IPCC_CLIENT_GPU 9
#endif
#ifndef IPCC_CLIENT_APSS
#define IPCC_CLIENT_APSS 8
#endif

#define MSM_HW_FENCE_FLAG_ENABLED_BIT DMA_FENCE_FLAG_USER_BITS
#define MSM_HW_FENCE_RESET_WITHOUT_ERROR   BIT(0)
#define MSM_HW_FENCE_RESET_WITHOUT_DESTROY BIT(1)

enum hw_fence_client_id {
	HW_FENCE_CLIENT_ID_CTX0,
	HW_FENCE_CLIENT_ID_CTL0,
	HW_FENCE_CLIENT_ID_CTL1,
	HW_FENCE_CLIENT_ID_CTL2,
	HW_FENCE_CLIENT_ID_CTL3,
	HW_FENCE_CLIENT_ID_CTL4,
	HW_FENCE_CLIENT_ID_CTL5,
	HW_FENCE_CLIENT_MAX,
};

struct msm_hw_fence_mem_addr {
	void *virtual_addr;
	phys_addr_t device_addr;
	size_t size;
	void *mem_data;
};

struct msm_hw_fence_hfi_queue_table_header {
	u32 version;
	u32 size;
	u32 qhdr0_offset;
	u32 qhdr_size;
	u32 num_q;
	u32 num_active_q;
};

struct msm_hw_fence_hfi_queue_header {
	u32 status;
	phys_addr_t start_addr;
	u32 type;
	u32 queue_size;
	u32 pkt_size;
	u32 pkt_drop_cnt;
	u32 rx_wm;
	u32 tx_wm;
	u32 rx_req;
	u32 tx_req;
	u32 rx_irq_status;
	u32 tx_irq_status;
	u32 read_index;
	u32 write_index;
};

struct msm_hw_fence_create_params {
	struct dma_fence *fence;
	u64 *handle;
};

static inline void *msm_hw_fence_register(enum hw_fence_client_id client_id,
	struct msm_hw_fence_mem_addr *mem_descriptor) { return ERR_PTR(-EOPNOTSUPP); }
static inline int msm_hw_fence_deregister(void *client_handle) { return 0; }
static inline int msm_hw_fence_create(void *client_handle,
	struct msm_hw_fence_create_params *params) { return -EOPNOTSUPP; }
static inline int msm_hw_fence_destroy(void *client_handle,
	struct dma_fence *fence) { return 0; }
static inline int msm_hw_fence_wait_update(void *client_handle,
	struct dma_fence **fence_list, u32 num_fences, bool create) { return -EOPNOTSUPP; }
static inline int msm_hw_fence_reset_client(void *client_handle, u32 reset_flags) { return 0; }
static inline int msm_hw_fence_update_txq(void *client_handle, u64 handle, u64 flags, u32 error) { return -EOPNOTSUPP; }
static inline int msm_hw_fence_trigger_signal(void *client_handle,
	u32 tx_client_id, u32 rx_client_id, u32 signal_id) { return -EOPNOTSUPP; }

#endif /* _MSM_HW_FENCE_H_ */
