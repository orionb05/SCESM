/**
 * @file hub_main.c
 * @brief Central hub application startup.
 */

#include "scesm_bringup.h"
#include "hub_ble.h"

void app_main(void)
{
    scesm_bringup_start("central hub");
    
    start_hub_ble_client();
}
