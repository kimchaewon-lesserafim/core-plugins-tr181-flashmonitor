/****************************************************************************
**
** Copyright (c) 2025 Capgemini
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#if !defined(__CPU_INFO_H__)
#define __CPU_INFO_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <amxc/amxc_macros.h>
#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_event.h>
#include <amxd/amxd_transaction.h>
#include <amxd/amxd_action.h>

#include <amxo/amxo.h>
#include <amxo/amxo_save.h>
#include <string.h>

#define PRIVATE __attribute__ ((visibility("hidden")))
#define UNUSED __attribute__((unused))
#define CONSTRUCTOR __attribute__((constructor))
#define DESTRUCTOR __attribute__((destructor))


#define FH_TIMER_TIMEOUT   5000

typedef struct _flash_health_app {
    amxd_dm_t* dm;
    amxo_parser_t* parser;
} flash_health_app_t;

int _fh_main(int reason,
              amxd_dm_t* dm,
              amxo_parser_t* parser);

amxd_dm_t* fh_get_dm(void);
amxc_var_t* fh_get_config(void);


typedef enum {
    FLASH_TYPE_NAND,
    FLASH_TYPE_NOR,
    FLASH_TYPE_EMMC,
    FLASH_TYPE_SPI,
    FLASH_TYPE_UNKNOWN
} FlashType;

typedef enum {
    STATUS_ENABLED,
    STATUS_ERRORED,
    STATUS_NOT_SUPPORTED
} FlashMonitoringStatus;

typedef enum {
    HEALTH_STATUS_NORMAL,
    HEALTH_STATUS_CRITICAL
} FlashHealthStatus;

typedef struct 
{
     amxd_object_t *object;
     FlashType type;
     char      name[128];
     char      version[128];
     char      vendorId[128];
     char      path[128];
     bool      enabled;
     FlashHealthStatus  healthStatus;
     FlashMonitoringStatus  monitoringStatus;
     char      emmcPreEolInfo[128];
     char      lifeTimeA[64];
     char      lifeTimeB[64];
     uint32_t  lifeTimeAThreshold;
     uint32_t  lifeTimeBThreshold;
     uint32_t  preEolThreshold;
     uint32_t  totalGoodBlocks;
     uint32_t  totalBadBlocks;
     uint32_t  badBlocksThreshold;
     amxp_timer_t *fh_timer;
     uint8_t  lifeTimeAHex;
     uint8_t  lifeTimeBHex;
     uint8_t  preEolHex;
} flash_health_t;



void flash_device_init (void);

void set_health_status (flash_health_t *fh, FlashHealthStatus status);

void fh_nand_check (flash_health_t *fh);

void fh_emmc_check (flash_health_t *fh);

amxd_trans_t* fh_trans_create(const amxd_object_t* const object);

amxd_status_t fh_trans_apply(amxd_trans_t* trans);

void flash_device_info (flash_health_t *fh, amxd_object_t *object);

void flash_health_restore_config (flash_health_t *fh, amxd_object_t *object);

void enable_flash_monitoring (flash_health_t *fh);

void disable_flash_monitoring (flash_health_t *fh);

void flash_set_default_status (flash_health_t *fh);

#define SYS_BLOCK_PATH "/sys/class/block/"
#define SYS_MTD_PATH   "/sys/class/mtd/"
#define BUFFER_SIZE    256

int get_emmc_version(const char *path, char *version_buf, size_t buf_size);
int get_emmc_version(const char *device_path, char *version_buf, size_t buf_size);
void check_emmc(const char *device);
void check_nand(const char *device);
void flash_details(void);
void trim_newline(char *str);
#ifdef __cplusplus
}
#endif

#endif // __FLASH_HEALTH_H_
