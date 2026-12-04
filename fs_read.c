#include "FFS.h"

#include <stdio.h>
#include <strings.h>
#include <stdint.h>

static int read_block(char name[5], int block_num) {
    CylinderGroup cylinder_group;
    Inode inode;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        int cylinder_offset = i*CYLINDER_GROUP_SIZE;

        fseek(disk_fp, cylinder_offset, SEEK_SET);
        fread(&cylinder_group, sizeof(cylinder_group), 1, disk_fp);

        for (int j = 0; j < INODES_PER_GROUP; ++j) {
            if (!file_used(&cylinder_group, j)) continue;
            inode = cylinder_group.inodes[j];

            if (strncasecmp(inode.name, name, 5) != 0) continue;
            if (inode.parent_start >> 7 != cwd) continue;
            if ((uint8_t)inode.flag_size >> 7) continue;

            if (!block_in_range(&inode, block_num)) {
                return -2;
            }

            int starting_block = (uint16_t)(inode.parent_start << 9) >> 9;
            int block_offset = cylinder_offset + (starting_block + block_num) * BLOCK_SIZE;
            fseek(disk_fp, block_offset, SEEK_SET);
            fread(disk_buffer, BLOCK_SIZE, 1, disk_fp);

            return 0;
        }
    }

    return -1;
}

void fs_read(char name[5], int block_num) {
    const int res = read_block(name, block_num);

    if (res == -1) {
        fprintf(stderr, "Error: File %.5s does not exist\n", name);
    } else if (res == -2) {
        fprintf(stderr, "Error: %.5s does not have block %d\n", name, block_num);
    }

}