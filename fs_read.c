#include "FFS.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

int read_block(char name[5], int block_num) {
    CylinderGroup cylinder_group;
    Inode inode;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        int cylinder_offset = i*CYLINDER_GROUP_SIZE;

        fseek(fp, cylinder_offset, SEEK_SET);
        fread(&cylinder_group, sizeof(cylinder_group), 1, fp);

        for (int j = 0; j < INODES_PER_GROUP; ++j) {
            inode = cylinder_group.inodes[j];
            if (strncasecmp(inode.name, name, 5) != 0) continue;

            if (!block_in_range(inode, block_num)) {
                return -2;
            }

            int block_offset = sizeof(CylinderGroup) + block_num*BLOCK_SIZE;
            fseek(fp, block_offset, SEEK_CUR);
            fread(buffer, sizeof(buffer), 1, fp);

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