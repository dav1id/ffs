#include "FFS.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>


void fs_buff(uint8_t buff[512]) {
    if (!is_mounted()) return;

    memset(disk_buffer, 0, sizeof(disk_buffer));
    memcpy(disk_buffer, buff, 512);
}