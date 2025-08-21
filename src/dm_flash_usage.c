#include "flash_health.h"
#include "dm_flash_health.h"

amxd_status_t _emmc_usage(UNUSED amxd_object_t* object,
                          amxd_param_t* param,
                          amxd_action_t reason,
                          UNUSED const amxc_var_t* const args,
                          amxc_var_t* const retval,
                          UNUSED void* priv) {
    amxd_status_t status = amxd_status_unknown_error;
    const char *param_name; 
    amxd_object_t* flash_device = NULL;
    flash_health_t *fh = NULL;

    when_null(param, exit);
    when_null (object, exit);

    flash_device = amxd_object_get_parent (object);
    when_null (flash_device->priv, exit);
    fh = (flash_health_t *) flash_device->priv;
    when_null (fh, exit);

    if(reason != action_param_read) {
        status = amxd_status_function_not_implemented;
        goto exit;
    }
    param_name = amxd_param_get_name (param);
    printf ("object name: %s\n", amxd_object_get_name (object, AMXD_OBJECT_NAMED));
    printf ("param name: %s\n", param_name);
    if (!strcmp (param_name, DM_LIFETIMEA))
        amxc_var_set(cstring_t, retval, fh->lifeTimeA);
    else if (!strcmp (param_name, DM_LIFETIMEB))
        amxc_var_set(cstring_t, retval, fh->lifeTimeB);
    else if (!strcmp (param_name, DM_LIFETIMEAHEX))
        amxc_var_set(uint32_t, retval, fh->lifeTimeAHex);
    else if (!strcmp (param_name, DM_LIFETIMEBHEX))
        amxc_var_set(uint32_t, retval, fh->lifeTimeBHex);
    else if (!strcmp (param_name, DM_PREEOLINFO))
        amxc_var_set(cstring_t, retval, fh->emmcPreEolInfo);
    else
        printf ("No Key set \n");
exit:
    return status;
}

amxd_status_t _nand_usage(UNUSED amxd_object_t* object,
                          amxd_param_t* param,
                          amxd_action_t reason,
                          UNUSED const amxc_var_t* const args,
                          amxc_var_t* const retval,
                          UNUSED void* priv) {

    amxd_status_t status = amxd_status_unknown_error;
    const char *param_name; 
    amxd_object_t* flash_device = NULL;
    flash_health_t *fh = NULL;

    when_null(param, exit);
    when_null (object, exit);

    flash_device = amxd_object_get_parent (object);
    when_null (flash_device->priv, exit);
    fh = (flash_health_t *) flash_device->priv;
    when_null (fh, exit);

    if(reason != action_param_read) {
        status = amxd_status_function_not_implemented;
        goto exit;
    }
    param_name = amxd_param_get_name (param);
    printf ("object name: %s\n", amxd_object_get_name (object, AMXD_OBJECT_NAMED));
    printf ("param name: %s\n", param_name);

    if (!strcmp (param_name, "TotalGoodBlocks"))
        amxc_var_set(uint32_t, retval, fh->totalGoodBlocks);
    else if (!strcmp (param_name, "TotalBadBlocks"))
        amxc_var_set(uint32_t, retval, fh->totalBadBlocks);
    else
        printf ("No Key set \n");
exit:
    return status;

}
