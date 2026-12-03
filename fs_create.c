#include "FFS.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

typedef struct { int full; int free_inodes; int free_blocks; } group_space;

group_space cylinder_group_space(CylinderGroup cylinder_group, int size) {
    uint64_t bits;
    group_space grp_space;
    grp_space.full = 1;

    memcpy(&bits, cylinder_group->free_inode_bitmap, 8); // 8 is the number of bytes
    const int inode_bitmap_ones = __builtin_popcountll(bits);
    int free_bits =  60 - (inode_bitmap_ones - 4); // the last 4 bits are always 1

    uint64_t block_bits[2];
    memcpy(&block_bits, cylinder_group->free_block_bitmap, 16);

    grp_space.free_inodes = free_bits;
    grp_space.free_blocks = 128 - __builtin_popcountll(block_bits[0]) - __builtin_popcountll(block_bits[1]);

    if (grp_space.free_inodes > 0 && grp_space.free_blocks >= size) {
        grp_space.full = 0;
    }

    return grp_space;
}

/**
    Returns -1 if there isn't any free inode in that cylinder group
    Returns -2 if there isn't any free block size in that cylinder group
 **/
int create_file_dir(CylinderGroup* cylinder_group, char name[5], int size) {
    uint8_t *free_inode_bitmap = cylinder_group->free_inode_bitmap;
    uint8_t *free_block_bitmap = cylinder_group->free_block_bitmap;

    Inode *inode = NULL;

    int inode_allocated = 0;
    for (int i = 0; i < INODES_PER_GROUP; ++i) {

        // Loop through to find if there are any with the same name
        for (int j = 0; j < INODES_PER_GROUP; ++j) {
            if (strcmp(cylinder_group->inodes[j].name, name) == 0) {
                fprintf(stderr, "Error: File or directory %s already exists\n", name);
                return -3;
            }
        }

        // we can use AND to automatically find the bit in the bitmap that isn't being used
        int used = (free_inode_bitmap[i / 8] >> (7 - i % 8)) & 1;
        if (used) continue;

        /*
            Start is going to be the starting bit in the 128 blocks
            run is going to be the incr of the number of blocks, and if run exceeds the size we want we break
            the loop

            free_block_bitmap[j / 8] >> (7 - j % 8) -> shifting it by the starting position
         */
        int block_start = -1, run = 0;
        for (int j = 1; j < 128; j++) {
            int b = (free_block_bitmap[j / 8] >> (7 - j % 8)) & 1;
            run = b ? 0 : run + 1;
            if (run == size) { block_start = j - size + 1; break; }
        }

        inode = &cylinder_group->inodes[i]; // needs & because cylinder_groups->inodes[1] already gives us the inode

        if (block_start == -1) return -2;

        // Calculates the position where it has to apply the OR for a specific byte
        free_inode_bitmap[i / 8] |= (uint8_t)(1 << (7 - i % 8));

        // basically nothing is going to let you interact with bits unless you do LSR/LSL
        for (int k = block_start; k < block_start + run; k++)
            free_block_bitmap[k/8] |= (uint16_t) 1 << (7 - k%8);

        // Setting the (parent_start)
        uint16_t parent_start = (uint16_t) cwd << 7 | block_start;
        inode->parent_start = parent_start;

        // TODO: Setting the flag size and group statistics

        inode_allocated = 1;
        break;
    }

    if (!inode_allocated) return -1;


    strncpy(inode->name, name, 5);
    return 0;
}

int select_cylinder_index(char name[5], int size) {
    CylinderGroup cylinder_group;
    int num_free_blocks = size; int cylinder;
    int blocks_found = 0; int free_inode_found = 0;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        const size_t cylinder_offset = (size_t) i * CYLINDER_GROUP_SIZE;

        fseek(fp, cylinder_offset, SEEK_SET);
        fread(cylinder_group, sizeof(cylinder_group), 1, fp);

        uint16_t group_statistics = cylinder_group.group_statistics;
        int free_inodes = (group_statistics << 3) >> 7;
        int free_blocks = (group_statistics << 9);

        if (free_inodes < 1) continue;
        free_inode_found = 1;

        if (free_blocks > num_free_blocks) {
            num_free_blocks = free_blocks;
            cylinder = i;
        } else if (free_blocks == num_free_blocks) {
            if (i < cylinder) {
                num_free_blocks = free_blocks;
                cylinder = i;

                blocks_found = 1;
            }
        }
    }

    if (!free_inode_found)
        fprintf(stderr, "Disk %s is full, cannot create %s\n", disk_name, name);


    if (!free_blocks_changed)
        fprintf(stderr, "Cannot allocate %d blocks on %s\n", size, disk_name);

    return cylinder;
}



void fs_create(char name[5], int size) {
    CylinderGroup cylinder_group;

    int group = cwd == 480 ? 0 : cwd / 60; // force the group for the root cylinder to be 0
    const size_t cylinder_offset = (size_t) group * CYLINDER_GROUP_SIZE;

    fseek(fp, cylinder_offset, SEEK_SET);
    fread(cylinder_group, sizeof(cylinder_group), 1, fp);

    group_space grp_space = cylinder_group_space(cylinder_group, size);

    int res = 0;
    int algo_res = 0;
    if (grp_space.full == 0) {
        res = create_file_dir(&cylinder_group, name, size);

        if (res == -1 || res == -2) {
            algo_res = select_cylinder_index(name, size);

            if (algo_res > -1)
                res = create_file_dir(&cylinder_group, name, size);

        }

    } else {
        algo_res = select_cylinder_index(name, size);

        if (algo_res > -1)
            res = create_file_dir(&cylinder_group, name, size);
    }

    if (res == -1){
        fprintf(stderr, "Error: Disk %s is full, cannot create %.5s\n", disk_name, name);
    } else if (res == -2) {
        fprintf(stderr, "Error: Cannot allocate %d blocks on %s\n", size, disk_name);
    }

    if (res == 0) {
        fseek(fp, group * CYLINDER_GROUP_SIZE, SEEK_SET);
        fwrite(cylinder_group, sizeof(CylinderGroup), 1, fp);
        fflush(fp);
    }
}