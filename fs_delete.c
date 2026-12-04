#include "FFS.h"
#include <stdio.h>
#include <stdint.h>

#include <strings.h>
#include <string.h>

int delete_by_inode(int parent_inode, char name[5], int name_cond) {
    CylinderGroup cylinder_group;
    Inode inode;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        int cylinder_offset = i*CYLINDER_GROUP_SIZE;

        fseek(disk_fp, cylinder_offset, SEEK_SET);
        fread(&cylinder_group, sizeof(cylinder_group), 1, disk_fp); // fp is moved to + sizeof(cylinder_group)

        for (int j = 0; j < INODES_PER_GROUP; ++j) {
            int used = (cylinder_group.free_inode_bitmap[j / 8] >> (7 - j % 8)) & 1;
            if (!used) continue;

            inode = cylinder_group.inodes[j];

            if (name_cond) {
                if (strncasecmp(inode.name, name, 5) != 0) continue;
            }

            if (inode.parent_start >> 7 == parent_inode) {
                // delete the file
                int inode_num = i * INODES_PER_GROUP + j;

                /*
                    1101 - Trying to set the 4th bit to 0
                    1 -> 01 -> 001 -> 0001 -> then inverted with ~
                 */
                cylinder_group.free_inode_bitmap[j / 8] &= ~(1 << (7 - j % 8));
                memset(&cylinder_group.inodes[j], 0, sizeof(Inode));

                int start_block = (uint16_t)(inode.parent_start << 9) >> 9;
                int size = (uint8_t)(inode.flag_size << 1) >> 1;
                uint8_t zero[BLOCK_SIZE] = {0};
                for (int b = start_block; b < start_block + size; ++b) {
                    cylinder_group.free_block_bitmap[b / 8] &= ~(1 << (7 - b % 8));
                    fseek(disk_fp, cylinder_offset + b * BLOCK_SIZE, SEEK_SET);
                    fwrite(zero, BLOCK_SIZE, 1, disk_fp);
                }
                update_group_statistics(&cylinder_group, i);

                fseek(disk_fp, cylinder_offset, SEEK_SET);
                fwrite(&cylinder_group, sizeof(CylinderGroup), 1, disk_fp);
                fflush(disk_fp);
                return inode_num;
            }
        }
    }

    if (name_cond) fprintf(stderr, "Error: File or directory %.5s does not exist\n", name);
    return -1;
}

static void delete_children(int parent_inode) {
    char unused_name[5] = {0};
    int child;
    while ((child = delete_by_inode(parent_inode, unused_name, 0)) != -1) delete_children(child);
}

void fs_delete(char name[5]) {
    if (!is_mounted()) return;

    const int returned_inode = delete_by_inode(cwd, name, 1);
    if (returned_inode == -1) return;
    delete_children(returned_inode);
}