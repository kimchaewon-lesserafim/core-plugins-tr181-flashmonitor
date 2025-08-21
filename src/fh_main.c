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

#include <stdio.h>
#include <dirent.h>

#include "flash_health.h"
#include "dm_flash_health.h"

char flash_type[BUFFER_SIZE] = "Unknown";
char device_name[BUFFER_SIZE] = "Unknown";
char vendor_id[BUFFER_SIZE] = "Unknown";
char fh_version[BUFFER_SIZE] = "Unknown";
char device_path[BUFFER_SIZE] = "Unknown";
char cid_raw[BUFFER_SIZE] = "Unknown";

#define VERSION_LINE_KEY "Extended CSD rev"
#define TEMP_FILE "/tmp/extcsd.txt"

/**
 * @struct flash_health_app_t
 * @brief Structure representing the Flash Health application context.
 */
static flash_health_app_t app;


/**
 * @fn amxd_dm_t* fh_get_dm(void)
 * @brief Retrieves the data model pointer for the Flash Health application.
 *
 * @return Pointer to the application's data model.
 */
amxd_dm_t* fh_get_dm(void) {
    return app.dm;
}

/**
 * @fn amxc_var_t* fh_get_config(void)
 * @brief Retrieves the configuration variable for the Flash Health application.
 *
 * @return Pointer to the application's configuration variable.
 */
amxc_var_t* fh_get_config(void) {
    return &app.parser->config;
}

void trim_newline(char *str) {
    size_t len = strlen(str);
    if (len && str[len - 1] == '\n') str[len - 1] = '\0';
}

int get_emmc_version(const char *path, char *version_buf, size_t buf_size) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "mmc extcsd read %s > %s", path, TEMP_FILE);

    // Run the command
    if (system(cmd) != 0) {
        fprintf(stderr, "Failed to run mmc extcsd read\n");
        return -1;
    }

    // Open the output file
    FILE *f = fopen(TEMP_FILE, "r");
    if (!f) {
        perror("Failed to open extcsd output file");
        return -1;
    }

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, VERSION_LINE_KEY)) {
            char *start = strchr(line, '(');
            char *end = strchr(line, ')');
            if (start && end && end > start) {
                size_t len = end - start - 1;
                if (len >= buf_size) len = buf_size - 1;
                strncpy(version_buf, start + 1, len);
                version_buf[len] = '\0';
                fclose(f);
                return 0;
            }
        }
    }

    fclose(f);
    fprintf(stderr, "Version line not found\n");
    return -1;
}

void check_emmc(const char *device) {
    strcpy(flash_type, "eMMC");
    strncpy(device_name, device, BUFFER_SIZE - 1);

    char path[BUFFER_SIZE], buffer[BUFFER_SIZE];
    char emmc_version[64] = {0};

    // Read CID
    snprintf(path, sizeof(path), "%s%s/device/cid", SYS_BLOCK_PATH, device);
    FILE *cid = fopen(path, "r");
    if (cid) {
        fgets(buffer, sizeof(buffer), cid);
        trim_newline(buffer);
        strcpy(cid_raw, buffer);
        fclose(cid);

        // Extract MID (first 2 hex chars)
        char mid_hex[3] = {0};
        strncpy(mid_hex, cid_raw, 2);
       // const char *vendor_name = lookup_emmc_vendor(mid_hex);
        strcpy(vendor_id, mid_hex);

        // Extract fh_version (PRV field, approx offset)
        strncpy(fh_version, cid_raw + 18, 2);
        fh_version[2] = '\0';
    }

    snprintf(device_path, sizeof(device_path), "/dev/%s", device);
    if (get_emmc_version(device_path, emmc_version, sizeof(emmc_version)) == 0) {
        strncpy(fh_version, emmc_version, sizeof(fh_version) - 1);
        fh_version[sizeof(fh_version) - 1] = '\0';
    } else {
        strcpy(fh_version, "Unknown");
    }
}

void check_nand(const char *mtd_name) {
    strcpy(flash_type, "NAND");
    strncpy(device_name, mtd_name, BUFFER_SIZE - 1);

    char path[BUFFER_SIZE], buffer[BUFFER_SIZE];

    // Manufacturer
    snprintf(path, sizeof(path), "%s%s/manufacturer", SYS_MTD_PATH, mtd_name);
    FILE *manuf = fopen(path, "r");
    if (manuf) {
        fgets(buffer, sizeof(buffer), manuf);
        trim_newline(buffer);
        strcpy(vendor_id, buffer);
        fclose(manuf);
    }

    // Version (optional)
    snprintf(path, sizeof(path), "%s%s/model", SYS_MTD_PATH, mtd_name);
    FILE *model = fopen(path, "r");
    if (model) {
        fgets(buffer, sizeof(buffer), model);
        trim_newline(buffer);
        strcpy(fh_version, buffer);
        fclose(model);
    }

    snprintf(device_path, sizeof(device_path), "/dev/%s", mtd_name);
}

void flash_details(void) {
    DIR *dir = opendir(SYS_BLOCK_PATH);
    struct dirent *entry;
    char path[BUFFER_SIZE*2], buffer[BUFFER_SIZE];

    while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, "mmcblk", 6) == 0) {
            snprintf(path, sizeof(path), "%s%s/device/type", SYS_BLOCK_PATH, entry->d_name);
            FILE *type = fopen(path, "r");
            if (type) {
                fgets(buffer, sizeof(buffer), type);
                fclose(type);
                if (strstr(buffer, "MMC")) {
                    check_emmc(entry->d_name);
                    break;
                }
            }
        } else if (strncmp(entry->d_name, "mtdblock", 8) == 0) {
            snprintf(path, sizeof(path), "%s%s/device/type", SYS_BLOCK_PATH, entry->d_name);
            FILE *type = fopen(path, "r");
            if (type) {
                fgets(buffer, sizeof(buffer), type);
                fclose(type);
                if (strstr(buffer, "nand")) {
                    // Convert mtdblockX → mtdX
                    char mtd_name[BUFFER_SIZE];
                    snprintf(mtd_name, sizeof(mtd_name), "mtd%c", entry->d_name[8]);
                    check_nand(mtd_name);
                    break;
                }
            }
        }
    }

    closedir(dir);

    // Output results
    printf("Flash Type     : %s\n", flash_type);
    printf("Device Name    : %s\n", device_name);
    printf("Vendor ID      : %s\n", vendor_id);
    printf("Version        : %s\n", fh_version);
    printf("Device Path    : %s\n", device_path);
    if (strcmp(flash_type, "eMMC") == 0)
        printf("Raw CID        : %s\n", cid_raw);

    amxd_trans_t trans;

    amxd_trans_init(&trans);
    amxd_trans_select_pathf(&trans, "Hardware.FlashDevice.");
    amxd_trans_add_inst(&trans, 0, "cpe-RootFlash");
    amxd_trans_set_value(cstring_t, &trans, "FlashType", flash_type);
    amxd_trans_set_value(cstring_t, &trans, "Name", device_name);
    amxd_trans_set_value(cstring_t, &trans, "Version", fh_version);
    amxd_trans_set_value(cstring_t, &trans, "VendorID", vendor_id);
    amxd_trans_set_value(cstring_t, &trans, "Path", device_path);
    amxd_trans_apply(&trans, fh_get_dm());
    amxd_trans_clean(&trans);
}

/**
 * @fn int _fh_main(int reason, amxd_dm_t* dm, amxo_parser_t* parser)
 * @brief Main entry function for the Flash Health application lifecycle.
 *
 * Handles initialization and cleanup based on the provided reason.
 *
 * @param reason Reason for invocation (0 = START, 1 = STOP).
 * @param dm Pointer to the application's data model.
 * @param parser Pointer to the application's parser.
 * @return Always returns 0.
 */
int _fh_main(int reason,
             amxd_dm_t* dm,
             amxo_parser_t* parser) {

    switch(reason) {
    case 0:     // START
        printf ("@@@@@@@@@  started\n");
        app.dm = dm;
        app.parser = parser;
	flash_details();
        flash_device_init();
        break;
    case 1:     // STOP
        printf ("@@@@@@@@@  stopped\n");
        app.dm = NULL;
        app.parser = NULL;
        break;
    }

    return 0;
}
