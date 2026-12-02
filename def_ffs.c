#include "FFS.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define NUM_CYLINDER_GROUPS 60
#define CYLINDER_GROUP_SIZE 64000

#define DISK_SIZE 512000
#define SUPERBLOCK_SIZE 6 //4 bytes for char, 2 bytes for uint8_t
#define INODE_SIZE 8

static size_t cylinder_group_size = sizeof(CylinderGroup);


/*
    finish #5
 */
void check_duplicate_files(FILE* fp) {

}


//#6
void fs_mount(char *new_disk_name){
    FILE* fp = fopen(new_disk_name, "wb");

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

            //4 -> every inode must have a parent inode (excl root inode = 480)
            if (parent_inode >= 0 && parent_inode <= 479) {
                const size_t parent_inode_offset =  inodes_offset + parent_inode*INODE_SIZE;
                fseek(fp, parent_inode_offset + i + 7, SEEK_SET);

                uint8_t parent_is_dir = 0;
                fread(&parent_is_dir, 1, 1, fp);
                fseek(fp, byte_offset + i, SEEK_SET);

                /// 4
                if (parent_is_dir == 0)
                    fprintf(stderr, "Error: File system in %s is inconsistent (error code: %d)\n", disk_name, 4);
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


/*
        uint8_t super_block; uint16_t group_statistics;
        uint8_t free_inode_bitmap[8]; uint8_t free_block_bitmap[16];

        fread(&super_block, 1, 6, fp);
        fread(&group_statistics, 1,16, fp);
        fread(&free_inode_bitmap, 1, 8, fp);
        fread(&free_block_bitmap, 1, 16, fp);

         int max_block_size = 0;
        for (int i = 0; i < INODES_PER_GROUP; i += INODE_SIZE) {
            fseek(fp, byte_offset + i, SEEK_SET);

            // Getting the parent_start in the inode
            fseek(fp, byte_offset + INODE_SIZE, SEEK_SET);

            uint16_t parent_start; uint8_t flag_size; uint32_t file_name;

            fread(&file_name, 1, 4, fp);
            fread(&parent_start, 1, 2, fp);
            fread(&flag_size, 1, 1, fp);

            const int start_block = parent_start << 9;
            const int parent_inode = parent_start >> 7;

            const int is_dir = flag_size >> 7;
            const int file_size = flag_size << 1;

            // 1
            int logical_inode_index = i % cylinder_group; // 1 - 60




            int inode_byte = i % 8;

            if (free_inode_bitmap)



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

            //4 -> every inode must have a parent inode (excl root inode = 480)
            if (parent_inode >= 0 && parent_inode <= 479) {
                const size_t parent_inode_offset =  inodes_offset + parent_inode*INODE_SIZE;
                fseek(fp, parent_inode_offset + i + 7, SEEK_SET);

                uint8_t parent_is_dir = 0;
                fread(&parent_is_dir, 1, 1, fp);
                fseek(fp, byte_offset + i, SEEK_SET);

                /// 4
                if (parent_is_dir == 0)
                    fprintf(stderr, "Error: File system in %s is inconsistent (error code: %d)\n", disk_name, 4);

            }

            // 2
            if (max_block_size > start_block)
                max_block_size = start_block;
        }

 */
