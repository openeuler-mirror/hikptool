/*
 * Copyright (c) 2025 Hisilicon Technologies Co., Ltd.
 * Hikptool is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include "ummu_common.h"
#include "hikptdev_plug.h"
#include "ummu_reg_dump.h"

/* ummu_dfx_reg default value */
#define DV_UMMU_SWIF_KCMDQ_DFX_CMD_CTRL_STATUS2 0x80828800
#define DV_UMMU_SWIF_UMCMD_CACHE_DFX2 0x010000
#define DV_UMMU_SWIF_UMCMD_CACHE_DFX4 0x01
#define DV_UMMU_UBIF_DFX0 0x0A00002A
#define DV_UMMU_UBIF_DSTEID_DFX 0x0410
#define DV_UMMU_TBU_TLB_LKUP_PROC 0x0155
#define DV_UMMU_TBU_PLB_LKUP_PROC 0x0155
#define DV_UMMU_TBU_PLB_STAT 0x1000
#define DV_UMMU_TBU_INVLD_MG_INFO 0x03F
#define DV_UMMU_TBU_RAB_STAT 0x0214000

static int ummu_dump_reg_rsp_data_check(struct hikp_cmd_ret *cmd_ret, size_t expected_size)
{
	size_t rsp_data_size;
	int ret;

	ret = hikp_rsp_normal_check(cmd_ret);
	if (ret) {
		printf("ummu command response check failed, ret: %d.\n", ret);
		return ret;
	}

	/*
	 * 兼容新老版本：服务端返回的寄存器数可能与本地结构体字段数不一致
	 * (老服务端缺尾部寄存器 / 新服务端多出尾部寄存器)。这里不强制要求
	 * 返回长度与本地结构体一致，仅完全无返回(0项)视为异常，由调用方按
	 * 实际每块有效字段数裁剪打印。
	 */
	rsp_data_size = cmd_ret->rsp_data_num * sizeof(uint32_t);
	if (cmd_ret->rsp_data_num == 0) {
		printf("ummu dump reg rsp size check failed, rsp size: %zu, expect size:%zu.\n",
		       rsp_data_size, expected_size);
		return -EINVAL;
	}

	return 0;
}

/*
 * 获取每块的服务端字段数(步长，单位为 uint32)。
 * 多块模式 cnt 为块数，服务端按 cnt 块平铺返回，能被 cnt 整除；
 * 单块模式按 1 块处理，步长即为返回字段总数。
 */
static uint32_t ummu_get_step_field(struct hikp_cmd_ret *cmd_ret, uint32_t cnt)
{
	if (cnt == 0)
		return 0;

	return cmd_ret->rsp_data_num / cnt;
}

/*
 * 获取每块实际有效(可打印)的字段数。
 * 兼容新老版本：服务端每块字段数可能与本地结构体字段数不一致，
 * 取两者较小值，保证解析不越界、多出的尾部字段不打印。
 */
static uint32_t ummu_get_valid_reg_num(uint32_t step_field, size_t max_size)
{
	uint32_t local_field = max_size / sizeof(uint32_t);

	return (step_field < local_field) ? step_field : local_field;
}

static void print_ummu_dfx_title(void)
{
	printf("UMMU DFX Register\t\t\t\tCurrent Value\t\t\t"
	       "Default Value\t\t\tUMMU ID\n");
	printf("-------------------------------------------------------------"
	       "------------------------------------------------------------\n");
}

static void dump_kcmd_reg_parse(struct ummu_kcmd_reg *reg, int id, uint32_t reg_num)
{
	uint32_t n = 0;

	if (reg_num > n++)
		printf("ummu_glb_err\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_glb_err, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_kcmdq_dfx_kcmd_status\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_kcmdq_dfx_kcmd_status, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_kcmdq_dfx_kcmd_err_status\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_kcmdq_dfx_kcmd_err_status, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_kcmdq_dfx_cmd_entry_status\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_kcmdq_dfx_cmd_entry_status, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_kcmdq_dfx_snp_err_cnt\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_kcmdq_dfx_snp_err_cnt, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_kcmdq_dfx_snp_status\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_kcmdq_dfx_snp_status, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_kcmdq_dfx_cmd_ctrl_status_1\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_kcmdq_dfx_cmd_ctrl_status_1, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_kcmdq_dfx_cmd_ctrl_status_2\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_kcmdq_dfx_cmd_ctrl_status_2,
		       DV_UMMU_SWIF_KCMDQ_DFX_CMD_CTRL_STATUS2, id);
	if (reg_num > n++)
		printf("ummu_dvm_receive_req_cnt\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_dvm_receive_req_cnt, 0, id);
	if (reg_num > n++)
		printf("ummu_dvm_send_req_cnt\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_dvm_send_req_cnt, 0, id);
	if (reg_num > n++)
		printf("ummu_dvm_req_info0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_dvm_req_info0, 0, id);
	if (reg_num > n++)
		printf("ummu_dvm_req_info1\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_dvm_req_info1, 0, id);
	if (reg_num > n++)
		printf("ummu_mcmd_que_ci\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_mcmd_que_ci, 0, id);
	if (reg_num > n++)
		printf("ummu_sync_timeout_info\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_sync_timeout_info, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_eventq_dfx_drop_cnt\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_eventq_dfx_drop_cnt, 0, id);
	if (reg_num > n++)
		printf("ummu_err_status_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_status_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_status_1\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_status_1, 0, id);
	if (reg_num > n++)
		printf("ummu_err_addr_0\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_addr_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_addr_1\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_addr_1, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_fsm_status_dfx0\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_fsm_status_dfx0, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_fsm_status_dfx1\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_fsm_status_dfx1, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_fsm_status_dfx2\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_fsm_status_dfx2, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_fsm_status_dfx3\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_fsm_status_dfx3, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_fsm_status_dfx4\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_fsm_status_dfx4, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_dfx_qid_status0\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_dfx_qid_status0, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_dfx_qid_status1\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_dfx_qid_status1, 0, id);
	if (reg_num > n++)
		printf("ummu_mcmd_que_pi\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_mcmd_que_pi, 0, id);
	printf("\n");
}

int ummu_dump_kcmd_execute(uint8_t kcmd_entry_no, uint8_t mcmdq_num, uint8_t ummu_id)
{
	struct ummu_reg_dump_para req_para = { 0 };
	struct hikp_cmd_header req_header = { 0 };
	uint32_t *rsp_data;
	struct hikp_cmd_ret *cmd_ret;
	size_t expected_size;
	uint32_t step_field, reg_num, cnt;
	int ret, idx;

	req_para.kcmd_entry_no = kcmd_entry_no;
	req_para.mcmdq_num = mcmdq_num;
	req_para.ummu_id = ummu_id;

	hikp_cmd_init(&req_header, UMMU_MOD, UMMU_CMD_DUMP, UMMU_KCMD_DUMP);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_para, sizeof(req_para));
	if (!cmd_ret)
		return -ENOSPC;
	expected_size = sizeof(struct ummu_kcmd_reg);
	ret = ummu_dump_reg_rsp_data_check(cmd_ret, expected_size);
	if (ret)
		goto free_cmd_ret;

	rsp_data = cmd_ret->rsp_data;
	print_ummu_dfx_title();
	if (ummu_id != MAX_UMMU_NUM) {
		step_field = ummu_get_step_field(cmd_ret, 1);
		reg_num = ummu_get_valid_reg_num(step_field, expected_size);
		dump_kcmd_reg_parse((struct ummu_kcmd_reg *)rsp_data, ummu_id, reg_num);
		goto free_cmd_ret;
	}

	ret = ummu_get_valid_cnt(&cnt);
	if (ret)
		goto free_cmd_ret;

	step_field = ummu_get_step_field(cmd_ret, cnt);
	reg_num = ummu_get_valid_reg_num(step_field, expected_size);
	for (idx = 0; idx < (int)cnt; idx++)
		dump_kcmd_reg_parse((struct ummu_kcmd_reg *)(rsp_data + idx * step_field), idx, reg_num);

free_cmd_ret:
	hikp_cmd_free(&cmd_ret);
	return ret;
}

static void dump_umcmd_reg_parse(struct ummu_umcmd_reg *reg, int id, uint32_t reg_num)
{
	uint32_t n = 0;

	if (reg_num > n++)
		printf("ummu_glb_err\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_glb_err, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_dfx_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_dfx_0, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_dfx_1\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_dfx_1, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_dfx_2\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_dfx_2, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_dfx_3\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_dfx_3, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_rr_win_dfx_0\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_rr_win_dfx_0, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_rr_win_dfx_1\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_rr_win_dfx_1, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_rr_win_dfx_2\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_rr_win_dfx_2, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_cache_dfx_1\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_cache_dfx_1, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_cache_dfx_2\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_cache_dfx_2,
		       DV_UMMU_SWIF_UMCMD_CACHE_DFX2, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_cache_dfx_3\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_cache_dfx_3, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_cache_dfx_4\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_cache_dfx_4,
		       DV_UMMU_SWIF_UMCMD_CACHE_DFX4, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_cache_dfx_5\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_cache_dfx_5, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_cache_dfx_6\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_cache_dfx_6, 0, id);
	if (reg_num > n++)
		printf("ummu_err_status_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_status_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_addr_0\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_addr_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_addr_1\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_addr_1, 0, id);
	if (reg_num > n++)
		printf("ummu_swif_umcmd_no_ready\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_swif_umcmd_no_ready, 0, id);
	printf("\n");
}

int ummu_dump_umcmd_execute(uint8_t cache_idx, uint8_t rr_win_num, uint8_t ummu_id)
{
	struct ummu_reg_dump_para req_para = { 0 };
	struct hikp_cmd_header req_header = { 0 };
	uint32_t *rsp_data;
	struct hikp_cmd_ret *cmd_ret;
	size_t expected_size;
	uint32_t step_field, reg_num, cnt;
	int ret, idx;

	req_para.cache_idx = cache_idx;
	req_para.rr_win_num = rr_win_num;
	req_para.ummu_id = ummu_id;

	hikp_cmd_init(&req_header, UMMU_MOD, UMMU_CMD_DUMP, UMMU_UMCMD_DUMP);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_para, sizeof(req_para));
	if (!cmd_ret)
		return -ENOSPC;
	expected_size = sizeof(struct ummu_umcmd_reg);
	ret = ummu_dump_reg_rsp_data_check(cmd_ret, expected_size);
	if (ret)
		goto free_cmd_ret;

	rsp_data = cmd_ret->rsp_data;
	print_ummu_dfx_title();
	if (ummu_id != MAX_UMMU_NUM) {
		step_field = ummu_get_step_field(cmd_ret, 1);
		reg_num = ummu_get_valid_reg_num(step_field, expected_size);
		dump_umcmd_reg_parse((struct ummu_umcmd_reg *)rsp_data, ummu_id, reg_num);
		goto free_cmd_ret;
	}

	ret = ummu_get_valid_cnt(&cnt);
	if (ret)
		goto free_cmd_ret;

	step_field = ummu_get_step_field(cmd_ret, cnt);
	reg_num = ummu_get_valid_reg_num(step_field, expected_size);
	for (idx = 0; idx < (int)cnt; idx++)
		dump_umcmd_reg_parse((struct ummu_umcmd_reg *)(rsp_data + idx * step_field), idx, reg_num);

free_cmd_ret:
	hikp_cmd_free(&cmd_ret);
	return ret;
}

static void dump_ubif_reg_parse(struct ummu_ubif_reg *reg, int id, uint32_t reg_num)
{
	uint32_t n = 0;

	if (reg_num > n++)
		printf("ummu_ubif_sync_dfx\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_sync_dfx, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_dfx_0\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_dfx_0, DV_UMMU_UBIF_DFX0, id);
	if (reg_num > n++)
		printf("ummu_ubif_dfx_1\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_dfx_1, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_dfx_2\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_dfx_2, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_dsteid_dfx\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_dsteid_dfx, DV_UMMU_UBIF_DSTEID_DFX, id);
	if (reg_num > n++)
		printf("ummu_ubif_kv_cache_ns_nse_mismatch_dfx_0\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_kv_cache_ns_nse_mismatch_dfx_0, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_kv_cache_ns_nse_mismatch_dfx_1\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_kv_cache_ns_nse_mismatch_dfx_1, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_kv_cache_ns_nse_mismatch_dfx_2\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_kv_cache_ns_nse_mismatch_dfx_2, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_kv_cache_ns_nse_mismatch_dfx_3\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_kv_cache_ns_nse_mismatch_dfx_3, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_kv_cache_ns_nse_mismatch_dfx_4\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_kv_cache_ns_nse_mismatch_dfx_4, 0, id);
	if (reg_num > n++)
		printf("ummu_err_status_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_status_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_addr_0\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_addr_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_addr_1\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_addr_1, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_queue_dfx\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_queue_dfx, 0, id);
	if (reg_num > n++)
		printf("ummu_ubif_kv_cache_dfx\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_ubif_kv_cache_dfx, 0, id);
	printf("\n");
}

int ummu_dump_ubif_execute(uint8_t ummu_id)
{
	struct ummu_reg_dump_para req_para = { 0 };
	struct hikp_cmd_header req_header = { 0 };
	uint32_t *rsp_data;
	struct hikp_cmd_ret *cmd_ret;
	size_t expected_size;
	uint32_t step_field, reg_num, cnt;
	int ret, idx;

	req_para.ummu_id = ummu_id;

	hikp_cmd_init(&req_header, UMMU_MOD, UMMU_CMD_DUMP, UMMU_UBIF_DUMP);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_para, sizeof(req_para));
	if (!cmd_ret)
		return -ENOSPC;
	expected_size = sizeof(struct ummu_ubif_reg);
	ret = ummu_dump_reg_rsp_data_check(cmd_ret, expected_size);
	if (ret)
		goto free_cmd_ret;

	rsp_data = cmd_ret->rsp_data;
	print_ummu_dfx_title();
	if (ummu_id != MAX_UMMU_NUM) {
		step_field = ummu_get_step_field(cmd_ret, 1);
		reg_num = ummu_get_valid_reg_num(step_field, expected_size);
		dump_ubif_reg_parse((struct ummu_ubif_reg *)rsp_data, ummu_id, reg_num);
		goto free_cmd_ret;
	}

	ret = ummu_get_valid_cnt(&cnt);
	if (ret)
		goto free_cmd_ret;

	step_field = ummu_get_step_field(cmd_ret, cnt);
	reg_num = ummu_get_valid_reg_num(step_field, expected_size);
	for (idx = 0; idx < (int)cnt; idx++)
		dump_ubif_reg_parse((struct ummu_ubif_reg *)(rsp_data + idx * step_field), idx, reg_num);

free_cmd_ret:
	hikp_cmd_free(&cmd_ret);
	return ret;
}

static void dump_tbu_reg_parse(struct ummu_tbu_reg *reg, int id, uint32_t reg_num)
{
	uint32_t n = 0;

	if (reg_num > n++)
		printf("ummu_tbu_tlb_lkup_proc\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_tlb_lkup_proc,
		       DV_UMMU_TBU_TLB_LKUP_PROC, id);
	if (reg_num > n++)
		printf("ummu_tbu_tlb_stat\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_tlb_stat, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_tlb_fault_cnt\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_tlb_fault_cnt, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_plb_lkup_proc\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_plb_lkup_proc,
		       DV_UMMU_TBU_PLB_LKUP_PROC, id);
	if (reg_num > n++)
		printf("ummu_tbu_plb_stat\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_plb_stat,
		       DV_UMMU_TBU_PLB_STAT, id);
	if (reg_num > n++)
		printf("ummu_tbu_plb_fault_cnt\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_plb_fault_cnt, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_invld_mg_info\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_invld_mg_info,
		       DV_UMMU_TBU_INVLD_MG_INFO, id);
	if (reg_num > n++)
		printf("ummu_tbu_rab_stat\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_rab_stat,
		       DV_UMMU_TBU_RAB_STAT, id);
	if (reg_num > n++)
		printf("ummu_tbu_rab_entry_info_0\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_rab_entry_info_0, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_cnt\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_cnt, 0, id);
	if (reg_num > n++)
		printf("ummu_dfx_tbu_perm_err_cnt\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_dfx_tbu_perm_err_cnt, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_dfx_0\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_dfx_0, 0, id);
	if (reg_num > n++)
		printf("ummu_dfx_ecc_monitor_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_dfx_ecc_monitor_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_status_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_status_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_misc1_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_misc1_0, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_iopf_sts0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_iopf_sts0, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_iopf_sts1\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_iopf_sts1, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_iopf_sts2\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_iopf_sts2, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_iopf_sts3\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_iopf_sts3, 0, id);
	if (reg_num > n++)
		printf("ummu_tbu_rab_tect_tag_info\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tbu_rab_tect_tag_info, 0, id);
	printf("\n");
}

int ummu_dump_tbu_execute(uint8_t rab_idx_half, uint8_t ummu_id)
{
	struct ummu_reg_dump_para req_para = { 0 };
	struct hikp_cmd_header req_header = { 0 };
	uint32_t *rsp_data;
	struct hikp_cmd_ret *cmd_ret;
	size_t expected_size;
	uint32_t step_field, reg_num, cnt;
	int ret, idx;

	req_para.rab_idx_half = rab_idx_half;
	req_para.ummu_id = ummu_id;

	hikp_cmd_init(&req_header, UMMU_MOD, UMMU_CMD_DUMP, UMMU_TBU_DUMP);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_para, sizeof(req_para));
	if (!cmd_ret)
		return -ENOSPC;
	expected_size = sizeof(struct ummu_tbu_reg);
	ret = ummu_dump_reg_rsp_data_check(cmd_ret, expected_size);
	if (ret)
		goto free_cmd_ret;

	rsp_data = cmd_ret->rsp_data;
	print_ummu_dfx_title();
	if (ummu_id != MAX_UMMU_NUM) {
		step_field = ummu_get_step_field(cmd_ret, 1);
		reg_num = ummu_get_valid_reg_num(step_field, expected_size);
		dump_tbu_reg_parse((struct ummu_tbu_reg *)rsp_data, ummu_id, reg_num);
		goto free_cmd_ret;
	}

	ret = ummu_get_valid_cnt(&cnt);
	if (ret)
		goto free_cmd_ret;

	step_field = ummu_get_step_field(cmd_ret, cnt);
	reg_num = ummu_get_valid_reg_num(step_field, expected_size);
	for (idx = 0; idx < (int)cnt; idx++)
		dump_tbu_reg_parse((struct ummu_tbu_reg *)(rsp_data + idx * step_field), idx, reg_num);

free_cmd_ret:
	hikp_cmd_free(&cmd_ret);
	return ret;
}

static void dump_tcu_reg_parse(struct ummu_tcu_reg *reg, int id, uint32_t reg_num)
{
	uint32_t n = 0;

	if (reg_num > n++)
		printf("ummu_tcu_ptw_queue_stat\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tcu_ptw_queue_stat, 0, id);
	if (reg_num > n++)
		printf("ummu_tcu_pptw_queue_pointer\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tcu_pptw_queue_pointer, 0, id);
	if (reg_num > n++)
		printf("ummu_tcu_pptw_queue_stat\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tcu_pptw_queue_stat, 0, id);
	if (reg_num > n++)
		printf("ummu_dfx_ecc_monitor_1\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_dfx_ecc_monitor_1, 0, id);
	if (reg_num > n++)
		printf("ummu_err_status_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_status_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_misc1_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_misc1_0, 0, id);
	if (reg_num > n++)
		printf("ummu_dfx_ecc_monitor_2\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_dfx_ecc_monitor_2, 0, id);
	if (reg_num > n++)
		printf("ummu_tcu_ptw_queue_pointer\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tcu_ptw_queue_pointer, 0, id);
	if (reg_num > n++)
		printf("ummu_tcu_pptw_queue_stat1\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tcu_pptw_queue_stat1, 0, id);
	if (reg_num > n++)
		printf("ummu_gpc_queue_pointer\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_gpc_queue_pointer, 0, id);
	if (reg_num > n++)
		printf("ummu_gpc_queue_stat\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_gpc_queue_stat, 0, id);
	if (reg_num > n++)
		printf("ummu_tcu_itf_stat0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tcu_itf_stat0, 0, id);
	if (reg_num > n++)
		printf("ummu_cct_req_que_sel_dfx\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_cct_req_que_sel_dfx, 0, id);
	if (reg_num > n++)
		printf("ummu_cct_req_que_info0_dfx\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_cct_req_que_info0_dfx, 0, id);
	if (reg_num > n++)
		printf("ummu_cct_req_que_info1_dfx\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_cct_req_que_info1_dfx, 0, id);
	if (reg_num > n++)
		printf("ummu_cct_req_que_info2_dfx\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_cct_req_que_info2_dfx, 0, id);
	if (reg_num > n++)
		printf("ummu_cct_req_que_info3_dfx\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_cct_req_que_info3_dfx, 0, id);
	if (reg_num > n++)
		printf("ummu_cct_req_que_info4_dfx\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_cct_req_que_info4_dfx, 0, id);
	if (reg_num > n++)
		printf("ummu_tcu_queue_stat\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_tcu_queue_stat, 0, id);
	printf("\n");
}

int ummu_dump_tcu_execute(uint8_t dfx_ptw_queue_probe_id, uint8_t dfx_pptw_queue_probe_id,
					uint8_t dfx_gpc_queue_probe_id, uint8_t cct_que_sel_dfx, uint8_t ummu_id)
{
	struct ummu_reg_dump_para req_para = { 0 };
	struct hikp_cmd_header req_header = { 0 };
	uint32_t *rsp_data;
	struct hikp_cmd_ret *cmd_ret;
	size_t expected_size;
	uint32_t step_field, reg_num, cnt;
	int ret, idx;

	req_para.dfx_ptw_queue_probe_id = dfx_ptw_queue_probe_id;
	req_para.dfx_pptw_queue_probe_id = dfx_pptw_queue_probe_id;
	req_para.dfx_gpc_queue_probe_id = dfx_gpc_queue_probe_id;
	req_para.cct_que_sel_dfx = cct_que_sel_dfx;
	req_para.ummu_id = ummu_id;

	hikp_cmd_init(&req_header, UMMU_MOD, UMMU_CMD_DUMP, UMMU_TCU_DUMP);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_para, sizeof(req_para));
	if (!cmd_ret)
		return -ENOSPC;
	expected_size = sizeof(struct ummu_tcu_reg);
	ret = ummu_dump_reg_rsp_data_check(cmd_ret, expected_size);
	if (ret)
		goto free_cmd_ret;

	rsp_data = cmd_ret->rsp_data;
	print_ummu_dfx_title();
	if (ummu_id != MAX_UMMU_NUM) {
		step_field = ummu_get_step_field(cmd_ret, 1);
		reg_num = ummu_get_valid_reg_num(step_field, expected_size);
		dump_tcu_reg_parse((struct ummu_tcu_reg *)rsp_data, ummu_id, reg_num);
		goto free_cmd_ret;
	}

	ret = ummu_get_valid_cnt(&cnt);
	if (ret)
		goto free_cmd_ret;

	step_field = ummu_get_step_field(cmd_ret, cnt);
	reg_num = ummu_get_valid_reg_num(step_field, expected_size);
	for (idx = 0; idx < (int)cnt; idx++)
		dump_tcu_reg_parse((struct ummu_tcu_reg *)(rsp_data + idx * step_field), idx, reg_num);

free_cmd_ret:
	hikp_cmd_free(&cmd_ret);
	return ret;
}

static void dump_sky_reg_parse(struct ummu_sky_reg *reg, int id, uint32_t reg_num)
{
	uint32_t n = 0;

	if (reg_num > n++)
		printf("ummu_err_status_0\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_status_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_addr_0\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_addr_0, 0, id);
	if (reg_num > n++)
		printf("ummu_err_addr_1\t\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_err_addr_1, 0, id);
	if (reg_num > n++)
		printf("ummu_sky_queue_pointer_sp\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_sky_queue_pointer_sp, 0, id);
	if (reg_num > n++)
		printf("ummu_sky_queue_addr_low_sp\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_sky_queue_addr_low_sp, 0, id);
	if (reg_num > n++)
		printf("ummu_sky_queue_addr_high_sp\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_sky_queue_addr_high_sp, 0, id);
	if (reg_num > n++)
		printf("ummu_sky_queue_stat0_sp\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_sky_queue_stat0_sp, 0, id);
	if (reg_num > n++)
		printf("ummu_sky_queue_stat1_sp\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_sky_queue_stat1_sp, 0, id);
	if (reg_num > n++)
		printf("ummu_sky_queue_stat2_sp\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_sky_queue_stat2_sp, 0, id);
	if (reg_num > n++)
		printf("ummu_sky_queue_stat3_sp\t\t\t\t0x%08x\t\t\t0x%08x\t\t\t%d\n",
		       reg->ummu_sky_queue_stat3_sp, 0, id);
	printf("\n");
}

int ummu_dump_sky_execute(uint8_t dfx_sky_queue_probe_id_sp, uint8_t ummu_id)
{
	struct ummu_reg_dump_para req_para = { 0 };
	struct hikp_cmd_header req_header = { 0 };
	uint32_t *rsp_data;
	struct hikp_cmd_ret *cmd_ret;
	size_t expected_size;
	uint32_t step_field, reg_num, cnt;
	int ret, idx;

	req_para.dfx_sky_queue_probe_id_sp = dfx_sky_queue_probe_id_sp;
	req_para.ummu_id = ummu_id;

	hikp_cmd_init(&req_header, UMMU_MOD, UMMU_CMD_DUMP, UMMU_SKY_DUMP);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_para, sizeof(req_para));
	if (!cmd_ret)
		return -ENOSPC;
	expected_size = sizeof(struct ummu_sky_reg);
	ret = ummu_dump_reg_rsp_data_check(cmd_ret, expected_size);
	if (ret)
		goto free_cmd_ret;

	rsp_data = cmd_ret->rsp_data;
	print_ummu_dfx_title();
	if (ummu_id != MAX_UMMU_NUM) {
		step_field = ummu_get_step_field(cmd_ret, 1);
		reg_num = ummu_get_valid_reg_num(step_field, expected_size);
		dump_sky_reg_parse((struct ummu_sky_reg *)rsp_data, ummu_id, reg_num);
		goto free_cmd_ret;
	}

	ret = ummu_get_valid_cnt(&cnt);
	if (ret)
		goto free_cmd_ret;

	step_field = ummu_get_step_field(cmd_ret, cnt);
	reg_num = ummu_get_valid_reg_num(step_field, expected_size);
	for (idx = 0; idx < (int)cnt; idx++)
		dump_sky_reg_parse((struct ummu_sky_reg *)(rsp_data + idx * step_field), idx, reg_num);

free_cmd_ret:
	hikp_cmd_free(&cmd_ret);
	return ret;
}

int ummu_get_valid_cnt(uint32_t *cnt)
{
	struct ummu_reg_dump_para req_para = { 0 };
	struct hikp_cmd_header req_header = { 0 };
	struct hikp_cmd_ret *cmd_ret;
	size_t expected_size;
	int ret;

	hikp_cmd_init(&req_header, UMMU_MOD, UMMU_CMD_DUMP, UMMU_CNT_DUMP);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_para, sizeof(req_para));
	if (!cmd_ret)
		return -ENOSPC;
	expected_size = sizeof(uint32_t);
	ret = ummu_dump_reg_rsp_data_check(cmd_ret, expected_size);
	if (ret)
		goto free_cmd_ret;
	*cnt = cmd_ret->rsp_data[0];
free_cmd_ret:
	hikp_cmd_free(&cmd_ret);
	return ret;
}

int ummu_dump_cnt_execute(void)
{
	uint32_t cnt;
	int ret;

	ret = ummu_get_valid_cnt(&cnt);
	if (ret)
		return ret;
	printf("ummu cnt = %u\n", cnt);
	return 0;
}

int ummu_set_sync_timeout(uint8_t sync_timeout_open, uint8_t ummu_id)
{
	struct ummu_reg_dump_para req_para = { 0 };
	struct hikp_cmd_header req_header = { 0 };
	struct hikp_cmd_ret *cmd_ret;
	uint32_t *sync_timeout_reg;
	size_t expected_size;
	uint32_t cnt;
	int ret, idx;

	req_para.sync_timeout_open = sync_timeout_open;
	req_para.ummu_id = ummu_id;

	hikp_cmd_init(&req_header, UMMU_MOD, UMMU_CMD_SYNC_TIMEOUT, 0);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_para, sizeof(req_para));
	if (!cmd_ret)
		return -ENOSPC;
	expected_size = sizeof(uint32_t);
	ret = ummu_dump_reg_rsp_data_check(cmd_ret, expected_size);
	if (ret)
		goto free_cmd_ret;

	sync_timeout_reg = cmd_ret->rsp_data;
	if (ummu_id != MAX_UMMU_NUM) {
		printf("UMMU id is %hhu\n", ummu_id);
		printf("ummu_sync_timeout_open = %u\n", *sync_timeout_reg);
		goto free_cmd_ret;
	}

	ret = ummu_get_valid_cnt(&cnt);
	if (ret)
		goto free_cmd_ret;

	for (idx = 0; idx < (int)cnt; idx++) {
		printf("UMMU id is %d\n", idx);
		printf("ummu_sync_timeout_open = %u\n", *(sync_timeout_reg + idx));
	}

free_cmd_ret:
	hikp_cmd_free(&cmd_ret);
	return ret;
}
