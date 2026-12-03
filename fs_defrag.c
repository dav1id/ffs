#include "FFS.h"

#include <stdio.h>
#include <strings.h>
#include <stdint.h>


static void copy_block(int g, int from, int to) {
    uint8_t tmp[BLOCK_SIZE];
    fseek(fp, (long) g * CYLINDER_GROUP_SIZE + (long) from * BLOCK_SIZE, SEEK_SET);
    fread(tmp, BLOCK_SIZE, 1, fp);
    fseek(fp, (long) g * CYLINDER_GROUP_SIZE + (long) to * BLOCK_SIZE, SEEK_SET);
    fwrite(tmp, BLOCK_SIZE, 1, fp);
}

static void zero_block(int g, int blk) {
    uint8_t zero[BLOCK_SIZE] = {0};
    fseek(fp, (long) g * CYLINDER_GROUP_SIZE + (long) blk * BLOCK_SIZE, SEEK_SET);
    fwrite(zero, BLOCK_SIZE, 1, fp);
}

void fs_defrag(void) {
    for (int g = 0; g < NUM_CYLINDER_GROUPS; ++g) {
        int order[INODES_PER_GROUP];
        int n = get_inode_order(g, order);        // file inodes, smallest start block first

        CylinderGroup cg;
        fseek(fp, (long) g * CYLINDER_GROUP_SIZE, SEEK_SET);
        fread(&cg, sizeof(CylinderGroup), 1, fp);

        int next = 1;                              // first block after the metadata
        for (int k = 0; k < n; ++k) {
            Inode *ino = &cg.inodes[order[k]];
            int start = (uint16_t)(ino->parent_start << 9) >> 9;
            int size = (uint8_t)(ino->flag_size << 1) >> 1;

            if (start != next) {
                for (int b = 0; b < size; ++b) copy_block(g, start + b, next + b);
                for (int b = 0; b < size; ++b)     // zero old blocks the new spot doesn't cover
                    if (start + b >= next + size) zero_block(g, start + b);
                ino->parent_start = (uint16_t)((ino->parent_start >> 7 << 7) | next);
            }
            next += size;
        }

        memset(cg.free_block_bitmap, 0, 16);       // rebuild: block 0 and 1..next-1 are used
        for (int b = 0; b < next; ++b)
            cg.free_block_bitmap[b / 8] |= (uint8_t)(1 << (7 - b % 8));

        fseek(fp, (long) g * CYLINDER_GROUP_SIZE, SEEK_SET);
        fwrite(&cg, sizeof(CylinderGroup), 1, fp);
        fflush(fp);
    }
}

/*
    get_inode_order returns the next inode that I have to sort. I sort by the smallest inode first
    I loop through the block_bitmap and find a place where I can squish it, then I move onto the next

    between any used blocks. To this end, starting with the file that has the smallest start block,
    the start block of every file in the file system must be moved over to the smallest numbered data block that
    is free
 */