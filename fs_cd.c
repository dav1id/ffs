#include "FFS.h"

#include <stdio.h>
#include <strings.h>
#include <stdint.h>

int change_cd(char name[5]) {
    CylinderGroup cylinder_group;
    Inode inode;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        int cylinder_offset = i*CYLINDER_GROUP_SIZE;

        fseek(fp, cylinder_offset, SEEK_SET);
        fread(&cylinder_group, sizeof(cylinder_group), 1, fp);

        for (int j = 0; j < INODES_PER_GROUP; ++j) {
            if (!file_used(&cylinder_group, j)) continue;
            inode = cylinder_group.inodes[j];

            if (strncasecmp(inode.name, name, 5) != 0) continue;
            if (inode.parent_start >> 7 != cwd) continue;
            if (!((uint8_t)inode.flag_size >> 7)) continue;

            if (strncasecmp(name, ".", 5) == 0) return 0;

            /*
                (Annotate this one)
             */
            if (strncasecmp(name, "..", 5) == 0) {
                if (cwd != 480) {
                    CylinderGroup cg;
                    fseek(fp, (cwd / 60) * CYLINDER_GROUP_SIZE, SEEK_SET);
                    fread(&cg, sizeof(CylinderGroup), 1, fp);
                    cwd = cg.inodes[cwd % 60].parent_start >> 7;
                }
                return 0;
            }

            cwd = i*INODES_PER_GROUP + j;
            return 0;
        }
    }

    return -1;
}

void fs_cd(char name[5]) {
    if (change_cd(name) < 0) {
        fprintf(stderr, "Error: Directory %.5s does not exist\n", name);
    }
}