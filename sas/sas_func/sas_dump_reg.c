/*
 * Copyright (c) 2022 Hisilicon Technologies Co., Ltd.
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
#include <unistd.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "hikptdev_plug.h"
#include "sas_common.h"
#include "sas_dump_reg.h"

static const struct sas_reg_name g_sas_global_regs[] = {
	{ "PHY_STATE",                0x0024 },
	{ "SAS_AXI_USER1",            0x0048 },
	{ "SAS_AXI_USER2",            0x004C },
	{ "SAS_AXI_USER3",            0x0050 },
	{ "SAS_HGC_SEND_DONE_CFG",    0x007C },
	{ "HGC_SIPC_DFX_SEL_CFG",     0x00C4 },
	{ "CFG_ABT_SET_QUERY_IPTT",   0x00D4 },
	{ "HGC_IOMB_PROC0_STATUS",    0x0100 },
	{ "HGC_IOMB_PROC1_STATUS",    0x0104 },
	{ "HGC_IOMB_PROC2_STATUS",    0x0108 },
	{ "HGC_IOMB_DMAC0_STATUS",    0x010C },
	{ "HGC_IOMB_DMAC1_STATUS",    0x0110 },
	{ "HGC_IOMB_DMAC2_STATUS",    0x0114 },
	{ "HGC_ABT_DFX_STATUS",       0x0118 },
	{ "HGC_DPH_DFX_STATUS1",      0x011C },
	{ "HGC_DPH_DFX_STATUS2",      0x0120 },
	{ "HGC_LM_DFX_STATUS1",       0x0124 },
	{ "HGC_LM_DFX_STATUS2",       0x0128 },
	{ "HGC_ICT_STATUS_DFX_ST",    0x0134 },
	{ "HGC_CQE_ECC_ADDR",         0x013C },
	{ "HGC_IOST_ECC_ADDR",        0x0140 },
	{ "HGC_DQE_ECC_ADDR",         0x0144 },
	{ "HGC_AXI_FIFO_ERR_INFO",    0x0154 },
	{ "ENT_INT_SRC1",             0x01B8 },
	{ "ENT_INT_SRC2",             0x01BC },
	{ "ENT_INT_SRC3",             0x01C0 },
	{ "SAS_ECC_INTR",             0x01E8 },
	{ "DQE_RVC_CNT",              0x0244 },
	{ "CQE_SEND_CNT",             0x0248 },
	{ "SAS_IOPS_CNT",             0x024C },
	{ "HGC_ECC_ERR",              0x07D0 },
	{ "DMAC_ECC_ERR",             0x07D4 },
	{ "SAS_HGC_LM_LIST_ERR_DFX0", 0x0B44 },
	{ "SAS_HGC_LM_LIST_ERR_DFX1", 0x0B48 },
	{ "SAS_HGC_IOMB_AWTMG_DFX",   0x0B4C },
	{ "SAS_PEH_DFX_MSI_INFO_0",   0x0B50 },
	{ "SAS_PEH_DFX_MSI_INFO_1",   0x0B54 },
};

static const struct sas_reg_name g_sas_phy_regs[] = {
	{ "HARD_PHY_LINK_RATE",       0x0004 },
	{ "RX_PRIMS_STATUS",          0x0098 },
	{ "TX_RX_AF_STATUS_ENQ",      0x00C0 },
	{ "STP_LINK_TIMEOUT_STATE",   0x0124 },
	{ "DMAC_TX_DIF_ORIG_VAL0",    0x0180 },
	{ "DMAC_TX_DIF_ORIG_VAL1",    0x0184 },
	{ "DMAC_TX_DIF_CAL_VAL0",     0x0188 },
	{ "DMAC_TX_DIF_CAL_VAL1",     0x018C },
	{ "DMAC_RX_DIF_ORIG_VAL0",    0x0190 },
	{ "DMAC_RX_DIF_ORIG_VAL1",    0x0194 },
	{ "DMAC_RX_DIF_CAL_VAL0",     0x0198 },
	{ "DMAC_RX_DIF_CAL_VAL1",     0x019C },
	{ "DMAC_AXI_ERR_IPTT",        0x01AC },
	{ "DMAC_RX_DUMP_ERR_INFO",    0x01B0 },
	{ "SAS_CHL_INT0",             0x01B4 },
	{ "SAS_CHL_INT1",             0x01B8 },
	{ "SAS_CHL_INT2",             0x01BC },
	{ "ERR_STAT_EN_L",            0x01E0 },
	{ "ERR_STAT_EN_H",            0x01E4 },
	{ "DMA_TX_DFX0",              0x0200 },
	{ "DMA_TX_DFX1",              0x0204 },
	{ "DMA_TX_DFX3",              0x020C },
	{ "DMA_TX_DFX4",              0x0210 },
	{ "DMA_RX_DFX0",              0x0220 },
	{ "DMA_RX_DFX1",              0x0224 },
	{ "DMA_RX_DFX2",              0x0228 },
	{ "DMA_RX_DFX3",              0x022C },
	{ "DMA_RX_DFX5",              0x0234 },
	{ "DMA_RX_DFX6",              0x0238 },
	{ "DMA_RX_DFX7",              0x023C },
	{ "DMA_TX_FIFO_DFX0",         0x0240 },
	{ "DMA_TX_FIFO_DFX1",         0x0244 },
	{ "DMA_RX_FIFO_DFX0",         0x0248 },
	{ "DMA_RX_FIFO_DFX1",         0x024C },
	{ "TRANS_DFX0",               0x0250 },
	{ "TRANS_DFX1",               0x0254 },
	{ "DFX_FIFO_CTRL",            0x03A0 },
	{ "DFX_FIFO_TRIGGER",         0x03A4 },
	{ "DFX_FIFO_TRIGGER_MSK",     0x03A8 },
	{ "DFX_FIFO_DUMP_MSK",        0x03AC },
	{ "DFX_FIFO_RD_DATA",         0x03B0 },
};

static const struct sas_reg_name g_sas_axi_regs[] = {
	{ "AM_CTRL_GLOBAL",           0x0 },
	{ "AM_CTRL_LATENCY_SEL",      0x4 },
	{ "AM_CFG_MAX_TRANS",         0x10 },
	{ "AM_CFG_SINGLE_PORT_MAX_TRANS", 0x14 },
	{ "AM_CFG_PORT_RD_EN",        0x18 },
	{ "AM_CFG_PORT_WR_EN",        0x1C },
	{ "AM_CURR_AW_W_FIFO_STS",    0x20 },
	{ "AM_CURR_PORT_STS",         0x100 },
	{ "AM_ROB_ECC_INT_STS",       0x104 },
	{ "AM_ROB_ECC_INT_MASK",      0x108 },
	{ "AM_ROB_ECC_ERR_ADDR",      0x10C },
	{ "AM_CURR_AVA_RD_LATENCY",   0x114 },
	{ "AM_CURR_RD_LATENCY",       0x118 },
	{ "AM_CURR_AVA_WR_LATENCY",   0x134 },
	{ "AM_CURR_WR_LATENCY",       0x138 },
	{ "AM_CURR_TRANS_RETURN",     0x150 },
	{ "AM_CURR_RD_TXID_STS_0",    0x160 },
	{ "AM_CURR_RD_TXID_STS_1",    0x164 },
	{ "AM_CURR_RD_TXID_STS_2",    0x168 },
	{ "AM_CURR_WR_TXID_STS_0",    0x170 },
	{ "AM_CURR_WR_TXID_STS_1",    0x174 },
	{ "AM_CURR_WR_TXID_STS_2",    0x178 },
};

static const struct sas_reg_name_info g_sas_dump_name_info[] = {
	{ g_sas_global_regs, sizeof(g_sas_global_regs) / sizeof(g_sas_global_regs[0]) },
	{ g_sas_phy_regs,    sizeof(g_sas_phy_regs)    / sizeof(g_sas_phy_regs[0]) },
	{ g_sas_axi_regs,    sizeof(g_sas_axi_regs)    / sizeof(g_sas_axi_regs[0]) },
};

static int sas_get_reg(const struct tool_sas_cmd *cmd, uint32_t *reg_save, uint32_t *reg_num)
{
	struct hikp_cmd_header req_header;
	struct hikp_cmd_ret *cmd_ret;
	struct sas_dump_req_para req_data = { 0 };

	req_data.chip_id = cmd->chip_id;
	req_data.die_id = cmd->die_id;
	req_data.phy_id = cmd->phy_id;

	hikp_cmd_init(&req_header, SAS_MOD, SAS_DUMP, cmd->sas_cmd_type);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_data, sizeof(req_data));
	if (cmd_ret == NULL || cmd_ret->status != 0 || cmd_ret->rsp_data_num > RESP_MAX_NUM || cmd_ret->rsp_data_num == 0) {
		printf("sas_dump excutes hikp_cmd_alloc err\n");
		hikp_cmd_free(&cmd_ret);
		return -1;
	}
	*reg_num = cmd_ret->rsp_data_num;
	for (uint32_t i = 0; i < *reg_num; i++)
		reg_save[i] = cmd_ret->rsp_data[i];

	hikp_cmd_free(&cmd_ret);
	return 0;
}

static void sas_print_reg(const uint32_t *reg_save, uint32_t reg_num, uint32_t cmd_type)
{
	const struct sas_reg_name_info *info;
	uint32_t i;

	if (reg_num == 0) {
		printf("SAS dump is failed\n");
		return;
	}
	printf("  sas reg dump list:\n");
	if (cmd_type >= DUMP_UNKNOWN_TYPE) {
		for (i = 0; i < reg_num; i++)
			printf("    0x%08x\n", reg_save[i]);
		return;
	}
	info = &g_sas_dump_name_info[cmd_type];
	for (i = 0; i < reg_num; i++) {
		if (i < info->num)
			printf("    %-32s[0x%04x] : 0x%08x\n",
			       info->regs[i].name, info->regs[i].offset, reg_save[i]);
		else
			printf("    0x%08x\n", reg_save[i]);
	}
}

int sas_reg_dump(struct tool_sas_cmd *cmd)
{
	int ret;
	uint32_t reg_num = 0;
	uint32_t reg_save[RESP_MAX_NUM] = { 0 };

	if (cmd == NULL)
		return -ENOSPC;

	ret = sas_get_reg(cmd, reg_save, &reg_num);
	if (ret)
		return ret;

	sas_print_reg(reg_save, reg_num, cmd->sas_cmd_type);

	return 0;
}
