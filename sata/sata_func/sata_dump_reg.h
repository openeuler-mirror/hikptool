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

#ifndef SATA_DUMP_REG_H
#define SATA_DUMP_REG_H

#include "sata_tools_include.h"

struct sata_dump_req_para {
	uint32_t chip_id;
	uint32_t die_id;
	uint32_t phy_id;
};

int sata_reg_dump(struct tool_sata_cmd *cmd);

struct sata_reg_name {
	const char *name;
	uint32_t offset;
};

struct sata_reg_name_info {
	const struct sata_reg_name *regs;
	uint32_t num;
};

#endif /* SATA_DUMP_REG_H */
