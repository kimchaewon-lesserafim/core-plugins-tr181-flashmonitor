#include "flash_health.h"
#include "emmc_health.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

 /**
  * @var const char *lifetimeStr[]
  * @brief String representations for eMMC device lifetime usage levels.
  */
const char *lifetimeStr[] = 
{
    "Not Defined",
    "0% - 10% device life time used",
    "10% - 20% device life time used",
    "20% - 30% device life time used",
    "30% - 40% device life time used",
    "40% - 50% device life time used",
    "50% - 60% device life time used",
    "60% - 70% device life time used",
    "70% - 80% device life time used",
    "80% - 90% device life time used",
    "90% - 100% device life time used",
    "Exceeded its maximum estimated device life time",
    "Reserved"
};

 /**
  * @var const char *preEolStr[]
  * @brief String representations for eMMC pre-EOL (End Of Life) information.
  */
const char *preEolStr[] = 
{
    "Not Defined",
    "Normal",
    "Warning", 
    "Urgent",
    "Reserved"
};

/**
 * @brief Converts a lifetime hex value to its corresponding string representation.
 *
 * @param hex The hex value representing device lifetime usage.
 * @param hexstr Pointer to the buffer where the string representation will be stored.
 */
void convert_lifetimehex_to_string (uint8_t hex, char *hexstr)
{
    if (hex <= 0x0B)
        strcpy (hexstr, lifetimeStr [hex]);
    else
        strcpy (hexstr, "Reserved"); 
}

/**
 * @brief Converts a pre-EOL hex value to its corresponding string representation.
 *
 * @param hex The hex value representing pre-EOL information.
 * @param hexstr Pointer to the buffer where the string representation will be stored.
 */
void convert_preeolinfo_to_string (uint8_t hex, char *hexstr)
{
    if (hex <= 0x03)
        strcpy (hexstr, preEolStr [hex]);
    else
        strcpy (hexstr, "Reserved"); 
}

/**
 * @brief Compares the current eMMC health values against configured thresholds and sets the health status.
 *
 * @param fh Pointer to the flash_health_t structure containing health information and thresholds.
 */
void emmc_compare_thresholds (flash_health_t *fh)
{
    FlashHealthStatus  status = HEALTH_STATUS_NORMAL;

    if ((fh->preEolHex !=0) && (fh->preEolHex >= fh->preEolThreshold))
    {
        status = HEALTH_STATUS_CRITICAL;
    }
    if ((fh->lifeTimeAHex != 0) && (fh->lifeTimeAHex >= (fh->lifeTimeAThreshold)))
    {
        status = HEALTH_STATUS_CRITICAL;
    }
    if ((fh->lifeTimeBHex != 0) && (fh->lifeTimeBHex >= (fh->lifeTimeBThreshold)))
    {
        status = HEALTH_STATUS_CRITICAL;
    }
    set_health_status (fh, status);
}

/**
 * @brief Retrieves eMMC lifetime and pre-EOL information from EXT_CSD register.
 *
 * Reads EXT_CSD register from the eMMC device, extracts lifetime and pre-EOL values,
 * and updates the flash_health_t structure.
 *
 * @param fh Pointer to the flash_health_t structure to be updated.
 * @return 0 on success, -1 on failure.
 */
int32_t flash_health_emc_get_lifetime (flash_health_t *fh) {
    char cmdbuf[256];
    char ext_csd[EXT_CSD_SIZE];

    snprintf (cmdbuf, 256, "mmc extcsd read %s > %s", fh->path, EXTCSD_BIN);
    system (cmdbuf);

    FILE *f = fopen(EXTCSD_BIN, "rb");
    if (!f) {
        perror("Error opening file");
        return -1;
    }

   // size_t read = fread(ext_csd, 1, EXT_CSD_SIZE, f);

    while (fgets(ext_csd, sizeof(ext_csd), f)) {
        if (strstr(ext_csd, "EXT_CSD_DEVICE_LIFE_TIME_EST_TYP_A")) {
            sscanf(ext_csd, "%*[^:]: 0x%hhx", &(fh->lifeTimeAHex));
        } else if (strstr(ext_csd, "EXT_CSD_DEVICE_LIFE_TIME_EST_TYP_B")) {
            sscanf(ext_csd, "%*[^:]: 0x%hhx", &(fh->lifeTimeBHex));
        } else if (strstr(ext_csd, "EXT_CSD_PRE_EOL_INFO")) {
            sscanf(ext_csd, "%*[^:]: 0x%hhx", &(fh->preEolHex));
        }
    }

    fclose(f);

   /*// if (read != EXT_CSD_SIZE) {

    //    printf("Error: EXT_CSD must be exactly 512 bytes (read %zu bytes)\n", read);

      //  return -1;

   // }

    fh->lifeTimeAHex = ext_csd[OFFSET_LIFE_TIME_A];

    fh->lifeTimeBHex = ext_csd[OFFSET_LIFE_TIME_B];

    fh->preEolHex = ext_csd[OFFSET_PRE_EOL]; */

    printf ("Fh Lifetime A: %x Lifetime B: %x preEol: %x",
                    fh->lifeTimeAHex, fh->lifeTimeBHex, fh->preEolHex);

    convert_lifetimehex_to_string (fh->lifeTimeAHex, fh->lifeTimeA);
    convert_lifetimehex_to_string (fh->lifeTimeBHex, fh->lifeTimeB);
    convert_preeolinfo_to_string (fh->preEolHex, fh->emmcPreEolInfo);

    return 0;
}

/**
 * @brief Checks the eMMC health by reading EXT_CSD and updating health status.
 *
 * @param fh Pointer to the flash_health_t structure to be checked and updated.
 */
void fh_emmc_check (flash_health_t *fh)
{
    /* get the emmc health by checking extcsd register */ 
    if (flash_health_emc_get_lifetime (fh) == 0)
    {
        emmc_compare_thresholds (fh);
    }
    else
    {
        printf ("Error in retrieving Flash health check \n");
    }
}
