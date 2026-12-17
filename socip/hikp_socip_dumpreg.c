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
#include "hikp_socip.h"
#include "tool_lib.h"
#include "tool_cmd.h"
#include "hikptdev_plug.h"

enum {
	CHIP_ID_INDEX = 0,
	DIE_ID_INDEX = 1,
	MODULE_ID_INDEX = 2,
	CONTROLLER_ID_INDEX = 3,
};
#define SOCIP_DUMP_REG_PARAM_NUM 4

struct dump_reg_param_t {
	uint8_t val;
	bool is_valid;
};

static const char *g_param_desc[SOCIP_DUMP_REG_PARAM_NUM] = {
	"chip id",
	"die id",
	"module id",
	"controller id",
};

static struct dump_reg_param_t g_dump_reg_param[SOCIP_DUMP_REG_PARAM_NUM] = {0};

static int cmd_socip_dump_help(struct major_cmd_ctrl *self, const char *argv)
{
	HIKP_SET_USED(argv);

	printf("\n  Usage: %s %s\n", self->cmd_ptr->name,
	       "-c <chipid> -d <dieid> -m <module_id> -i <controller_id>");
	printf("\n         %s\n", self->cmd_ptr->help_info);
	printf("\n  Options:\n\n");
	printf("    -h, %-15s %s\n", "--help", "the help info");
	printf("    -c, %-15s %s\n", "--chip id", "the chip id");
	printf("    -d, %-15s %s\n", "--die id", "the die id");
	printf("    -m, %-15s %s\n", "--module id", "e.g. 1:i2c 2:gpio 3:spi 4:sfc 5:btc");
	printf("    -i, %-15s %s\n", "--controller id",
	       "e.g. while the module is i2c, 0:i2c0 1:i2c1 ...");

	return 0;
}

static int get_param(struct major_cmd_ctrl *self, const char *argv, uint32_t index)
{
	struct dump_reg_param_t *param = &g_dump_reg_param[index];

	if (string_toub(argv, &param->val)) {
		snprintf(self->err_str, sizeof(self->err_str), "%s=%s\n",
			 g_param_desc[index], argv);
		self->err_no = -EINVAL;
		return -EINVAL;
	}
	param->is_valid = true;

	return 0;
}

static int cmd_chip_id(struct major_cmd_ctrl *self, const char *argv)
{
	return get_param(self, argv, CHIP_ID_INDEX);
}

static int cmd_die_id(struct major_cmd_ctrl *self, const char *argv)
{
	return get_param(self, argv, DIE_ID_INDEX);
}

static int cmd_module_id(struct major_cmd_ctrl *self, const char *argv)
{
	return get_param(self, argv, MODULE_ID_INDEX);
}

static int cmd_controller_id(struct major_cmd_ctrl *self, const char *argv)
{
	return get_param(self, argv, CONTROLLER_ID_INDEX);
}

static bool check_socip_dumpreg_param(void)
{
	struct dump_reg_param_t *param = &g_dump_reg_param[0];
	bool ret = true;
	uint32_t i;

	for (i = 0; i < HIKP_ARRAY_SIZE(g_dump_reg_param); i++) {
		if (!param->is_valid) {
			ret = false;
			HIKP_ERROR_PRINT("%s is not set\n", g_param_desc[i]);
		}
		param++;
	}

	return ret;
}

static const struct socip_reg_info_t g_i2c_reg_table[] = {
	{ "HISI_I2C_FRAME_CTRL", 0x0000 },
	{ "HISI_I2C_SLV_ADDR", 0x0004 },
	{ "HISI_I2C_SS_SCL_HCNT", 0x0010 },
	{ "HISI_I2C_SS_SCL_LCNT", 0x0014 },
	{ "HISI_I2C_FS_SCL_HCNT", 0x0018 },
	{ "HISI_I2C_FS_SCL_LCNT", 0x001c },
	{ "HISI_I2C_HS_SCL_HCNT", 0x0020 },
	{ "HISI_I2C_HS_SCL_LCNT", 0x0024 },
	{ "HISI_I2C_FIFO_CTRL", 0x0028 },
	{ "HISI_I2C_FIFO_STATE", 0x002c },
	{ "HISI_I2C_SDA_HOLD", 0x0030 },
	{ "HISI_I2C_FS_SPK_LEN", 0x0038 },
	{ "HISI_I2C_HS_SPK_LEN", 0x003c },
	{ "HISI_I2C_INT_MSTAT", 0x0044 },
	{ "HISI_I2C_INT_MASK", 0x004c },
	{ "HISI_I2C_TRANS_STATE", 0x0050 },
	{ "HISI_I2C_TRANS_ERR", 0x0054 },
};

static const struct socip_reg_info_t g_gpio_reg_table[] = {
	{ "SYN_GPIO_SWPORTA_DR", 0x00 },
	{ "SYN_GPIO_SWPORTA_DDR", 0x04 },
	{ "SYN_GPIO_INTEN", 0x30 },
	{ "SYN_GPIO_INTMASK", 0x34 },
	{ "SYN_GPIO_INTTYPE_LEVEL", 0x38 },
	{ "SYN_GPIO_INT_POLARITY", 0x3c },
	{ "SYN_GPIO_INTSTATUS", 0x40 },
	{ "SYN_GPIO_RAW_INTSTATUS", 0x44 },
	{ "SYN_GPIO_PORTA_DEBOUNCE", 0x48 },
	{ "SYN_GPIO_EXT_PORTA", 0x50 },
	{ "SYN_GPIO_INT_DEDGE", 0x54 },
	{ "SYN_GPIO_LS_SYNC", 0x60 },
	{ "SYN_GPIO_INTCOMB_MASK", 0xffc },
	{ "HISI_GPIO_SWPORT_DR_ST_WX", 0x8008 },
	{ "HISI_GPIO_SWPORT_DDR_ST_WX", 0x8018 },
	{ "HISI_GPIO_INTEN_ST_WX", 0x8028 },
	{ "HISI_GPIO_INTMASK_ST_WX", 0x8038 },
	{ "HISI_GPIO_INTTYPE_EDGE_ST_WX", 0x8048 },
	{ "HISI_GPIO_INT_POLARITY_ST_WX", 0x8058 },
	{ "HISI_GPIO_DEBOUNCE_ST_WX", 0x8068 },
	{ "HISI_GPIO_INTSTATUS_WX", 0x8070 },
	{ "HISI_GPIO_RAW_INTSTATUS_WX", 0x8074 },
	{ "HISI_GPIO_EXT_PORT_WX", 0x8080 },
	{ "HISI_GPIO_LS_SYNC_WX", 0x8090 },
	{ "HISI_GPIO_INTCOMB_MASK_WX", 0x80a0 },
	{ "HISI_GPIO_INT_DEDGE_ST", 0x80b8 },
};

static const struct socip_reg_info_t g_i2c_reg_table_hip11[] = {
	{ "I2C_FRAME_CTRL", 0x0000 },
	{ "I2C_SLV_ADDR", 0x0004 },
	{ "I2C_CMD_TXDATA", 0x0008 },
	{ "I2C_RXDATA", 0x000c },
	{ "I2C_SS_SCL_HCNT", 0x0010 },
	{ "I2C_SS_SCL_LCNT", 0x0014 },
	{ "I2C_FS_SCL_HCNT", 0x0018 },
	{ "I2C_FS_SCL_LCNT", 0x001c },
	{ "I2C_HS_SCL_HCNT", 0x0020 },
	{ "I2C_HS_SCL_LCNT", 0x0024 },
	{ "I2C_FIFO_CTRL", 0x0028 },
	{ "I2C_FIFO_STATE", 0x002c },
	{ "I2C_SDA_HOLD", 0x0030 },
	{ "I2C_DMA_CTRL", 0x0034 },
	{ "I2C_FS_SPK_LEN", 0x0038 },
	{ "I2C_HS_SPK_LEN", 0x003c },
	{ "I2C_TX_INT_CLR", 0x0040 },
	{ "I2C_INT_MSTAT", 0x0044 },
	{ "I2C_RX_INT_CLR", 0x0048 },
	{ "I2C_INT_MASK", 0x004c },
	{ "I2C_TRANS_STATE", 0x0050 },
	{ "I2C_TRANS_ERR", 0x0054 },
	{ "I2C_I2C_VERSION", 0x0058 },
};

static const struct socip_reg_info_t g_gpio_reg_table_hip11[] = {
	{ "GPIO_SWPORT_DR", 0x00 },
	{ "GPIO_SWPORT_DDR", 0x04 },
	{ "GPIO_INTEN", 0x0c },
	{ "GPIO_INTMASK", 0x10 },
	{ "GPIO_INTTYPE_LEVEL", 0x14 },
	{ "GPIO_INT_POLARITY", 0x18 },
	{ "GPIO_INT_DEDGE", 0x1c },
	{ "GPIO_DEBOUNCE", 0x20 },
	{ "GPIO_RAW_INTSTATUS", 0x24 },
	{ "GPIO_INTSTATUS", 0x28 },
	{ "GPIO_PORTA_EOI", 0x2c },
	{ "GPIO_SWPORT_DR_SYN", 0x00 },
	{ "GPIO_SWPORT_DDR_SYN", 0x04 },
	{ "GPIO_INTEN_SYN", 0x30 },
	{ "GPIO_INTMASK_SYN", 0x34 },
	{ "GPIO_INTTYPE_LEVEL_SYN", 0x38 },
	{ "GPIO_INT_POLARITY_SYN", 0x3c },
	{ "GPIO_INTSTATUS_SYN", 0x40 },
	{ "GPIO_RAW_INTSTATUS_SYN", 0x44 },
	{ "GPIO_DEBOUNCE_SYN", 0x48 },
	{ "GPIO_PORTA_EOI_SYN", 0x4c },
	{ "GPIO_EXT_PORT_SYN", 0x50 },
	{ "GPIO_INT_DEDGE2", 0x54 },
	{ "GPIO_LS_SYNC_SYN", 0x60 },
	{ "GPIO_INTCOMB_MASK_SYN", 0xffc },
	{ "GPIO_SWPORT_DR_SET_WX", 0x8000 },
	{ "GPIO_SWPORT_DR_CLR_WX", 0x8004 },
	{ "GPIO_SWPORT_DR_ST_WX", 0x8008 },
	{ "GPIO_SWPORT_DDR_SET_WX", 0x8010 },
	{ "GPIO_SWPORT_DDR_CLR_WX", 0x8014 },
	{ "GPIO_SWPORT_DDR_ST_WX", 0x8018 },
	{ "GPIO_INTEN_SET_WX", 0x8020 },
	{ "GPIO_INTEN_CLR_WX", 0x8024 },
	{ "GPIO_INTEN_ST_WX", 0x8028 },
	{ "GPIO_INTMASK_SET_WX", 0x8030 },
	{ "GPIO_INTMASK_CLR_WX", 0x8034 },
	{ "GPIO_INTMASK_ST_WX", 0x8038 },
	{ "GPIO_INTTYPE_EDGE_SET_WX", 0x8040 },
	{ "GPIO_INTTYPE_EDGE_CLR_WX", 0x8044 },
	{ "GPIO_INTTYPE_EDGE_ST_WX", 0x8048 },
	{ "GPIO_INT_POLARITY_SET_WX", 0x8050 },
	{ "GPIO_INT_POLARITY_CLR_WX", 0x8054 },
	{ "GPIO_INT_POLARITY_ST_WX", 0x8058 },
	{ "GPIO_DEBOUNCE_SET_WX", 0x8060 },
	{ "GPIO_DEBOUNCE_CLR_WX", 0x8064 },
	{ "GPIO_DEBOUNCE_ST_WX", 0x8068 },
	{ "GPIO_INTSTATUS_WX", 0x8070 },
	{ "GPIO_RAW_INTSTATUS_WX", 0x8074 },
	{ "GPIO_PORTA_EOI_WX", 0x8078 },
	{ "GPIO_EXT_PORT_WX", 0x8080 },
	{ "GPIO_LS_SYNC_WX", 0x8090 },
	{ "GPIO_INTCOMB_MASK_WX", 0x80a0 },
	{ "GPIO_INT_DEDGE_CLR_WX", 0x80b4 },
	{ "GPIO_INT_DEDGE_CLR_WX_2", 0x80b4 },
	{ "GPIO_INT_DEDGE_ST_WX", 0x80b8 },
};

static const struct socip_reg_info_t g_sfc_reg_table[] = {
	{ "HISI_SFC_GLOBAL_CONFIG", 0x0100 },
	{ "HISI_SFC_TIMING", 0x0110 },
	{ "HISI_SFC_INT_RAW_STATUS", 0x0120 },
	{ "HISI_SFC_INT_STATUS", 0x0124 },
	{ "HISI_SFC_INT_MASK", 0x0128 },
	{ "HISI_SFC_BUS_CONFIG1", 0x0200 },
	{ "HISI_SFC_BUS_CONFIG2", 0x0204 },
	{ "HISI_SFC_BUS_FLASH_SIZE", 0x0210 },
	{ "HISI_SFC_BUS_BASE_ADDR_CS0", 0x0214 },
	{ "HISI_SFC_BUS_BASE_ADDR_CS1", 0x0218 },
	{ "HISI_SFC_PP_TIMING", 0x0254 },
	{ "HISI_SFC_RAM_TMOD_LOW", 0x0318 },
	{ "HISI_SFC_MEM_ECC_INFO1", 0x0320 },
	{ "HISI_SFC_RAM_TMOD_HIGH", 0x0324 },
	{ "HISI_SFC_MEM_ECC_ERR_INJ", 0x0328 },
	{ "HISI_SFC_ARB_WIP_TIMEOUT", 0x0340 },
	{ "HISI_SFC_ARB_CFG", 0x0344 },
	{ "HISI_SFC_ARB_LOCK_TIMEOUT_CNT", 0x0348 },
	{ "HISI_SFC_CMD_REQ_TIMEOUT_CNT", 0x034c },
	{ "HISI_SFC_SC_PRO_SAF_CMD0", 0x0550 },
	{ "HISI_SFC_SC_PRO_SAF_CMD1", 0x0554 },
	{ "HISI_SFC_SC_PRO_SAF_CMD2", 0x0558 },
	{ "HISI_SFC_SC_PRO_SAF_CMD3", 0x055c },
	{ "HISI_SFC_SC_PRO_SAF_CMD4", 0x0560 },
	{ "HISI_SFC_SC_STD_CMD", 0x0564 },
	{ "HISI_SFC_SC_DIDO_CMD", 0x0568 },
	{ "HISI_SFC_SC_DIO_CMD", 0x056c },
	{ "HISI_SFC_SC_QIQO_CMD", 0x0570 },
	{ "HISI_SFC_SC_QIO_CMD", 0x0574 },
	{ "HISI_SFC_SC_CTRL", 0x0578 },
	{ "HISI_SFC_DEBUG_INFO0", 0x0600 },
	{ "HISI_SFC_DEBUG_INFO1", 0x0604 },
};

static const struct socip_reg_info_t g_btc_reg_table[] = {
	{ "BTC_SUBCTRL_BT_CTRL", 0x000 },
	{ "BTC_SUBCTRL_BT_INTMASK", 0x002 },
	{ "BTC_SUBCTRL_BMC_INT_EN", 0x00c },
	{ "BTC_SUBCTRL_BMC_EN", 0x100 },
	{ "BTC_SUBCTRL_EP_ECAM_OFFSET", 0x10c },
	{ "BTC_SUBCTRL_B2H_INT_PAD_SEL", 0x120 },
	{ "BTC_SUBCTRL_BTC_TIMEOUT_EN", 0x124 },
	{ "BTC_SUBCTRL_BTC_TIMEOUT_THRESHOLD", 0x128 },
	{ "BTC_SUBCTRL_BTCTRL", 0x210 },
	{ "BTC_SUBCTRL_BMC_WRITE_BUFFER_OFFSET", 0x220 },
	{ "BTC_SUBCTRL_BMC_WRITE_CTRL_OFFSET", 0x224 },
	{ "BTC_SUBCTRL_BMC_READ_BUFFER_OFFSET", 0x230 },
	{ "BTC_SUBCTRL_BMC_READ_CTRL_OFFSET", 0x234 },
	{ "BTC_SUBCTRL_RST_OUT_PULSE_WIDTH", 0x250 },
	{ "BTC_SUBCTRL_RST_IN_FILTER", 0x254 },
	{ "BTC_SUBCTRL_B2H_INT_FILTER", 0x258 },
	{ "BTC_SUBCTRL_HWRST_EN", 0x260 },
	{ "BTC_SUBCTRL_BT_STATUS", 0x300 },
	{ "BTC_SUBCTRL_SC_INT_RAS_INTMASK", 0x404 },
	{ "BTC_SUBCTRL_SC_INT_RAS_INT_ST", 0x408 },
};

static const struct socip_reg_info_t g_syn_spi_reg_table[] = {
	{ "SYN_SPI_CTRL0", 0x00 },
	{ "SYN_SPI_SSIENR", 0x08 },
	{ "SYN_SPI_BAUDR", 0x14 },
	{ "SYN_SPI_TXFLTR", 0x18 },
	{ "SYN_SPI_RXFLTR", 0x1c },
	{ "SYN_SPI_TXFLR", 0x20 },
	{ "SYN_SPI_RXFLR", 0x24 },
	{ "SYN_SPI_SR", 0x28 },
	{ "SYN_SPI_IMR", 0x2c },
	{ "SYN_SPI_ISR", 0x30 },
	{ "SYN_SPI_RISR", 0x34 },
};

static const struct socip_reg_info_t g_hisi_spi_reg_table[] = {
	{ "HISI_SPI_CSCR", 0x00 },
	{ "HISI_SPI_CR", 0x04 },
	{ "HISI_SPI_ENR", 0x08 },
	{ "HISI_SPI_FIFOC", 0x0c },
	{ "HISI_SPI_IMR", 0x10 },
	{ "HISI_SPI_SR", 0x1c },
	{ "HISI_SPI_RISR", 0x20 },
	{ "HISI_SPI_ISR", 0x24 },
	{ "HISI_SPI_ECC_BYPASS", 0x30 },
	{ "HISI_SPI_ERR_INJ_EN", 0x34 },
	{ "HISI_SPI_ECC_INJ", 0x38 },
};

static const struct socip_reg_info_t *get_socip_spi_reg_table(
					const struct socip_dump_reg_req_data_t *req_data)
{
	struct hikp_cmd_header req_header = {0};
	const struct socip_reg_info_t *reg_table = g_syn_spi_reg_table;
	struct hikp_cmd_ret *cmd_ret;

	hikp_cmd_init(&req_header, SOCIP_MOD, HIKP_SOCIP_CMD_GET_SPIMODE, 0);
	cmd_ret = hikp_cmd_alloc(&req_header, req_data, sizeof(*req_data));
	if (cmd_ret != NULL && cmd_ret->status == 0 &&
	    cmd_ret->rsp_data_num >= 1 && cmd_ret->rsp_data[0] == 0)
		reg_table = g_hisi_spi_reg_table;
	hikp_cmd_free(&cmd_ret);

	return reg_table;
}

static const struct socip_reg_info_t *get_socip_reg_table(uint32_t module, uint32_t data_num,
							  const struct socip_dump_reg_req_data_t *req_data)
{
	switch (module) {
	case HIKP_SOCIP_SUBCMD_DUMPREG_I2C:
		if (data_num == HIKP_ARRAY_SIZE(g_i2c_reg_table))
			return g_i2c_reg_table;
		if (data_num == HIKP_ARRAY_SIZE(g_i2c_reg_table_hip11))
			return g_i2c_reg_table_hip11;
		break;
	case HIKP_SOCIP_SUBCMD_DUMPREG_GPIO:
		if (data_num == HIKP_ARRAY_SIZE(g_gpio_reg_table))
			return g_gpio_reg_table;
		if (data_num == HIKP_ARRAY_SIZE(g_gpio_reg_table_hip11))
			return g_gpio_reg_table_hip11;
		break;
	case HIKP_SOCIP_SUBCMD_DUMPREG_SPI:
		if (data_num == HIKP_ARRAY_SIZE(g_syn_spi_reg_table))
			return get_socip_spi_reg_table(req_data);
		break;
	case HIKP_SOCIP_SUBCMD_DUMPREG_SFC:
		if (data_num == HIKP_ARRAY_SIZE(g_sfc_reg_table))
			return g_sfc_reg_table;
		break;
	case HIKP_SOCIP_SUBCMD_DUMPREG_BTC:
		if (data_num == HIKP_ARRAY_SIZE(g_btc_reg_table))
			return g_btc_reg_table;
		break;
	default:
		break;
	}

	return NULL;
}

void dump_reg_info(const uint32_t *reg_data, uint32_t data_num, const struct socip_reg_info_t *reg_table)
{
#define ONE_LINE_PRINT_DATA_NUM 4
	uint32_t i;

	if (reg_table != NULL) {
		for (i = 0; i < data_num; i++)
			printf("0x%04x: 0x%08x    %s\n", reg_table[i].offset, reg_data[i],
			       reg_table[i].name);
		return;
	}

	for (i = 0; i < data_num; i++) {
		if (!(i % ONE_LINE_PRINT_DATA_NUM)) {
			if (i)
				printf("\n");
			printf("%08x:", i); // print offset
		}

		printf("%08x ", reg_data[i]);
	}
	printf("\n");
}

static void hikp_socip_dumpreg_execute(struct major_cmd_ctrl *self)
{
	struct dump_reg_param_t *param = &g_dump_reg_param[0];
	struct hikp_cmd_header req_header = {0};
	struct socip_dump_reg_req_data_t req_data = {0};
	struct hikp_cmd_ret *cmd_ret;

	if (!check_socip_dumpreg_param()) {
		self->err_no = -EINVAL;
		cmd_socip_dump_help(self, NULL);
		return;
	}

	req_data.chip_id  = param[CHIP_ID_INDEX].val;
	req_data.die_id = param[DIE_ID_INDEX].val;
	req_data.controller_id = param[CONTROLLER_ID_INDEX].val;
	hikp_cmd_init(&req_header, SOCIP_MOD, HIKP_SOCIP_CMD_DUMPREG, param[MODULE_ID_INDEX].val);
	cmd_ret = hikp_cmd_alloc(&req_header, &req_data, sizeof(req_data));
	if (!cmd_ret || cmd_ret->status != 0) {
		self->err_no = -EINVAL;
		HIKP_ERROR_PRINT("hikp_cmd_alloc\n");
		hikp_cmd_free(&cmd_ret);
		return;
	}

	dump_reg_info(&cmd_ret->rsp_data[0], cmd_ret->rsp_data_num,
		      get_socip_reg_table(param[MODULE_ID_INDEX].val, cmd_ret->rsp_data_num,
					  &req_data));
	hikp_cmd_free(&cmd_ret);
}

static void cmd_socip_dump_reg_init(void)
{
	struct major_cmd_ctrl *major_cmd = get_major_cmd();

	major_cmd->option_count = 0;
	major_cmd->execute = hikp_socip_dumpreg_execute;

	cmd_option_register("-h", "--help", false, cmd_socip_dump_help);
	cmd_option_register("-c", "--chip", true, cmd_chip_id);
	cmd_option_register("-d", "--die", true, cmd_die_id);
	cmd_option_register("-m", "--module", true, cmd_module_id);
	cmd_option_register("-i", "--controller", true, cmd_controller_id);
}

HIKP_CMD_DECLARE("socip_dumpreg", "Dump SoCIP registers", cmd_socip_dump_reg_init);
