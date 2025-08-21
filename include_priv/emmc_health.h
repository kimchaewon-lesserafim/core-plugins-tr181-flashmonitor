#define EXTCSD_BIN "/tmp/extcsd.bin"
#define EXT_CSD_SIZE 512
#define OFFSET_PRE_EOL 267
#define OFFSET_LIFE_TIME_A 268
#define OFFSET_LIFE_TIME_B 269

void convert_lifetimehex_to_string (uint8_t hex, char *hexstr);
void convert_preeolinfo_to_string (uint8_t hex, char *hexstr);
int32_t flash_health_emc_get_lifetime (flash_health_t *fh);
void emmc_compare_thresholds (flash_health_t *fh);
