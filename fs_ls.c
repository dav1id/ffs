#include "FFS.h"

#include <stdio.h>
#include <strings.h>
#include <stdint.h>

void print_parent_dir(int current_count) {
    if (cwd == 480) {
        printf("%-10s %3d\n", "..", current_count);
        return;
    }

    CylinderGroup cylinder_group;
    fseek(disk_fp, (long)(cwd / 60) * CYLINDER_GROUP_SIZE, SEEK_SET);
    fread(&cylinder_group, sizeof(CylinderGroup), 1, disk_fp);
    int parent = cylinder_group.inodes[cwd % 60].parent_start >> 7;

    printf("%-10s %3d\n", "..", get_num_children(parent));
}

void fs_ls(void) {
    CylinderGroup cylinder_group;

    char rows[480][32];
    int count = 0;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        int cylinder_offset = i*CYLINDER_GROUP_SIZE;

        fseek(disk_fp, cylinder_offset, SEEK_SET);
        fread(&cylinder_group, sizeof(cylinder_group), 1, disk_fp);

        for (int j = 0; j < INODES_PER_GROUP; ++j) {
            int used = (cylinder_group.free_inode_bitmap[j / 8] >> (7 - j % 8)) & 1;
            if (!used) continue;

            Inode inode = cylinder_group.inodes[j];
            if (inode.parent_start >> 7 != cwd) continue;
            uint8_t is_dir = inode.flag_size >> 7;

            if (!is_dir) {
                int blocks = inode.flag_size;
                if (blocks % 2 == 0)
                    snprintf(rows[count++], 32, "%-10.5s %3.0f KB\n", inode.name, blocks / 2.0);
                else
                    snprintf(rows[count++], 32, "%-10.5s %3.1f KB\n", inode.name, blocks / 2.0);
            } else {
                int inode_global_index =i*INODES_PER_GROUP + j;
                snprintf(rows[count++], 32, "%-10.5s %3d\n", inode.name, get_num_children(inode_global_index));
            }
        }
    }

    printf("%-10s %3d\n", ".", count + 2);
    print_parent_dir(count+2);
    for (int k = 0; k < count; k++) printf("%s", rows[k]);
}

int get_num_children(int idx) {
    CylinderGroup cg;
    int count = 0;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        fseek(disk_fp, (long) i * CYLINDER_GROUP_SIZE, SEEK_SET);
        fread(&cg, sizeof(CylinderGroup), 1, disk_fp);

        for (int j = 0; j < INODES_PER_GROUP; ++j) {
            int used = (cg.free_inode_bitmap[j / 8] >> (7 - j % 8)) & 1;
            if (!used) continue;
            if ((cg.inodes[j].parent_start >> 7) == idx) count++;
        }
    }

    return count + 2;
}