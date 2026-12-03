#include "FFS.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

FILE *fp = NULL;
int cwd = 480;
char* disk_name = NULL;
uint8_t buffer[512] = {0};

static size_t cylinder_group_size = sizeof(CylinderGroup);

void fs_mount(char *new_disk_name){
    // TODO: #5, #6, #7
    disk_name = new_disk_name;
    fp = fopen(new_disk_name, "wb");

    if (fp < 0) {
        char error_message[64] = "Error: Cannot Find ";
        strcat(error_message, new_disk_name);
    }

    size_t byte_offset = 0;
    int cylinder_group = 0;

    while (byte_offset != DISK_SIZE) {
        CylinderGroup cylinderGroup;
        fread(&cylinderGroup, 1,  sizeof(CylinderGroup), fp);

        Superblock sb = cylinderGroup.sb;
        uint16_t group_statistics;

        uint8_t free_inode_bitmap[8] = cylinderGroup.free_inode_bitmap;
        uint8_t free_block_bitmap[16] = cylinderGroup.free_block_bitmap;

        const Inode *inodes = cylinderGroup.inodes;

        int max_block_size = 0;

        for (int i = 0; i < INODES_PER_GROUP; ++i) {
            Inode inode = inodes[i];

            const int start_block = inode.parent_start << 9;
            const int parent_inode = inode.parent_start >> 7;

            const int is_dir = inode.flag_size >> 7;
            const int file_size = inode.flag_size << 1;

            // 1
            // get location in the fre_inode_bitmap
            if (is_dir == 0) {
                // 2
                if (start_block < 1 || start_block > 127) // what to do about error
                    fprintf(stderr, "Error: File system in %s is inconsistent (error code: %d)\n", disk_name, 2);

            } else {
                // 3
                if (start_block != 0 || file_size > 0)
                    fprintf(stderr, "Error: File system in %s is inconsistent (error code: %d)\n", disk_name, 3);
            }

            //4
            if (parent_inode % 60 == i || (parent_inode >= 481 && parent_inode <= 511))
                fprintf(stderr, "Error: File system in %s is inconsistent (error code: %d)\n", disk_name, 4);

            if (parent_inode >= 0 && parent_inode <= 479) {
             /*
                TODO: Then the parent inode must be in use and marked as a directory (4)
              */
            }

            // 2
            if (max_block_size > start_block)
                max_block_size = start_block;
        }

        if (max_block_size > 127 || max_block_size < 1)
           fprintf(stderr, "Error: File system in %s is inconsistent (error code: %d)\n", disk_name, 2); // handle error message


        byte_offset += CYLINDER_GROUP_SIZE;
        fseek(fp, byte_offset, SEEK_SET);
    }
}


int block_in_range(const Inode *inode, int block_num) {
    int size = inode->flag_size & 0x7F;      // low 7 bits = size in blocks
    return block_num >= 0 && block_num < size;
}

int file_used(CylinderGroup* cylinder_group, int inode_index) {
    return cylinder_group.free_inode_bitmap[j / 8] >> (7 - inode_index % 8) & 1;
}