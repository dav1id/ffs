#include "FFS.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>


void fs_buff(uint8_t buff[512]) {
    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, buff, 512);
}