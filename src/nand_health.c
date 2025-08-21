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
    char line[4];  // Enough to hold "0\n" or "1\n" and null terminator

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

