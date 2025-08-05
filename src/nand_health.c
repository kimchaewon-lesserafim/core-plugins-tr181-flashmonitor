/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2025 Capgemini America
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
**
** Subject to the terms and conditions of this license, each copyright holder
** and contributor hereby grants to those receiving rights under this license
** a perpetual, worldwide, non-exclusive, no-charge, royalty-free, irrevocable
** (except for failure to satisfy the conditions of this license) patent license
** to make, have made, use, offer to sell, sell, import, and otherwise transfer
** this software, where such license applies only to those patent claims, already
** acquired or hereafter acquired, licensable by such copyright holder or contributor
** that are necessarily infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright holders and
** non-copyrightable additions of contributors, in source or binary form) alone;
** or
**
** (b) combination of their Contribution(s) with the work of authorship to which
** such Contribution(s) was added by such copyright holder or contributor, if,
** at the time the Contribution is added, such addition causes such combination
** to be necessarily infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any copyright
** holder or contributor is granted under this license, whether expressly, by
** implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
** SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
** CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
** OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
** USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include "flash_health.h"
#include "nand_health.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ioctl sioctl
int sioctl (int fd, long int cmd, void *data);
int read_block_status(int index);

/**
 * @brief Retrieves NAND block parameters and updates the flash health structure.
 *
 * This function reads the NAND block table for the device specified in the
 * flash_health_t structure and updates the total good and bad blocks.
 *
 * @param fh Pointer to the flash_health_t structure.
 * @return true if parameters were successfully retrieved, false otherwise.
 */
static bool fh_get_nand_params (flash_health_t *fh)
{
	nand_block_table_t info;
	memset (&info, 0, sizeof (info));
	printf ("fh_get_nand_params\n");
	if (!flash_health_read_nand_block_table(fh->path, &info))
	{
		fh->totalGoodBlocks = info.good_blocks;
		fh->totalBadBlocks = info.bad_blocks;
		return true;
	}
	return false;
}

/**
 * @brief Checks the health of the NAND device and updates its status.
 *
 * This function calculates the percentage of bad blocks and sets the health
 * status to critical or normal based on the configured threshold.
 *
 * @param fh Pointer to the flash_health_t structure.
 */
void fh_nand_check (flash_health_t *fh)
{
	uint32_t bb=0;
	uint32_t gb=0;
	uint32_t bbpercent = 0;
	printf ("fh_nand_check...\n");
	bool rv =  fh_get_nand_params (fh);
	if (rv == true)
	{
		bb = fh->totalBadBlocks;
		gb = fh->totalGoodBlocks;
		bbpercent = (100 * bb)/(bb + gb);

		printf ("BB Percent is %d\n", bbpercent);
		if (bbpercent >= fh->badBlocksThreshold)
		{
			set_health_status (fh, HEALTH_STATUS_CRITICAL);
		}
		else
		{
			set_health_status (fh, HEALTH_STATUS_NORMAL);
		}
	}

	return;

}

/**
 * @brief Reads the NAND block table for a given MTD device path.
 *
 * This function opens the specified MTD device, retrieves its information,
 * and counts the number of bad blocks. The results are stored in the
 * nand_block_table_t structure.
 *
 * @param mtd_path Path to the MTD device.
 * @param info Pointer to nand_block_table_t structure to store block information.
 * @return 0 on success, negative value on failure.
 */
int flash_health_read_nand_block_table(const char *mtd_path, nand_block_table_t *info) {
	int fd = open(mtd_path, O_RDONLY);
	struct mtd_info_user mtd;
	if (fd < 0) {
		perror("Failed to open MTD device");
		return -1;
	}
	if (ioctl(fd, MEMGETINFO, &mtd) < 0) {
		perror("MEMGETINFO failed");
		close(fd);
		return -2;
	}
	int block_count = mtd.size / mtd.erasesize;
	printf ("### block count %d\n", block_count);
	int bad_blocks = 0;
	for (int i = 0; i < block_count; i++) {
		off_t offs = (off_t)i * mtd.erasesize;
		int ret = ioctl(fd, MEMGETBADBLOCK, &offs);
		if (ret < 0) {
			perror("MEMGETBADBLOCK failed");
			close(fd);
			return -3;
		}
		if (ret == 1) bad_blocks++;
	}
	info->total_blocks = block_count;
	info->bad_blocks = bad_blocks;
	info->good_blocks = block_count - bad_blocks;
	info->block_size = mtd.erasesize;
	close(fd);
	return 0;
}

int sioctl (int fd, long int cmd, void *data)
{
	struct mtd_info_user *info = (struct mtd_info_user *)data;
	off_t *poffs = (off_t *)data;
	fd = fd;
	switch (cmd)
	{
	case MEMGETBADBLOCK:
		if ((*poffs % 10) == 0)
			return read_block_status (*poffs);
		else
			return 0;
	case MEMGETINFO:
		info->size = 128 * 4095;
		info->erasesize = 128;
		return 0;
	default:
		break;
	}
	return 0;
}


int read_block_status(int index) {
	FILE *file = fopen("/tmp/bad_blocks.txt", "r");
	if (!file) {
		perror("Error opening file");
		return -1;
	}

	int current_index = 0;
	char line[4]; // Enough to hold "0\n" or "1\n" and null terminator

	while (fgets(line, sizeof(line), file)) {
		if (current_index == index) {
			fclose(file);
			return atoi(line);
		}
		current_index++;
	}

	fclose(file);
	fprintf(stderr, "Index out of range\n");
	return -1;
}

