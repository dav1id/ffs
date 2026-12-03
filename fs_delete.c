#include "FFS.h"
#include <stdio.h>
#include <strings.h>

int delete_by_inode(int parent_inode, char name[5], int name_cond) {
    CylinderGroup cylinder_group;
    Inode inode;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        int cylinder_offset = i*CYLINDER_GROUP_SIZE;

        fseek(fp, cylinder_offset, SEEK_SET);
        fread(&cylinder_group, sizeof(cylinder_group), 1, fp);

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
                memset(inode, 0, sizeof(Inode));

                fwrite(cylinder_group, sizeof(CylinderGroup), 1, fp);
                return inode_num;
            }
        }
    }

    fprintf(stderr, "Error: File or directory %.5s does not exist\n", name);
    return -1;
}

void fs_delete(char name[5]) {
    const int returned_inode = delete_by_inode(cwd, name, 1);
    delete_by_inode(returned_inode, name, 0);
}