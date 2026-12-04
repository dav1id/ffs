#include "FFS.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>

FILE *disk_fp = NULL;
int cwd = 480;
char* disk_name = NULL;
uint8_t disk_buffer[512] = {0};

static char disk_name_buf[256];

static Inode *inode_by_global_index(CylinderGroup groups[], int global_index) {
    return &groups[global_index / INODES_PER_GROUP].inodes[global_index % INODES_PER_GROUP];
}

static int inode_in_use(CylinderGroup groups[], int global_index) {
    return file_used(&groups[global_index / INODES_PER_GROUP], global_index % INODES_PER_GROUP);
}

static int block_in_use(CylinderGroup *cylinder_group, int block_index) {
    return (cylinder_group->free_block_bitmap[block_index / 8] >> (7 - block_index % 8)) & 1;
}

// 1
static int inode_states_valid(CylinderGroup groups[], int g) {
    static const uint8_t zero_inode[sizeof(Inode)] = {0};

    for (int j = 0; j < INODES_PER_GROUP; ++j) {
        Inode *inode = &groups[g].inodes[j];

        if (file_used(&groups[g], j)) {
            if (inode->name[0] == 0) return 0;
        } else if (memcmp(inode, zero_inode, sizeof(Inode)) != 0) {
            return 0;
        }
    }
    return 1;
}

// 2
static int file_blocks_in_range(CylinderGroup groups[], int g) {
    for (int j = 0; j < INODES_PER_GROUP; ++j) {
        if (!file_used(&groups[g], j)) continue;

        Inode *inode = &groups[g].inodes[j];
        int is_dir = (uint8_t)inode->flag_size >> 7;
        if (is_dir) continue;

        int start_block = (uint16_t)(inode->parent_start << 9) >> 9;
        int file_size = (uint8_t)(inode->flag_size << 1) >> 1;
        int last_block = start_block + file_size - 1;

        if (start_block < 1 || start_block > 127 || last_block < 1 || last_block > 127) return 0;
    }
    return 1;
}

// 3
static int directories_have_no_blocks(CylinderGroup groups[], int g) {
    for (int j = 0; j < INODES_PER_GROUP; ++j) {
        if (!file_used(&groups[g], j)) continue;

        Inode *inode = &groups[g].inodes[j];
        int is_dir = (uint8_t)inode->flag_size >> 7;
        if (!is_dir) continue;

        int start_block = (uint16_t)(inode->parent_start << 9) >> 9;
        int file_size = (uint8_t)(inode->flag_size << 1) >> 1;

        if (start_block != 0 || file_size != 0) return 0;
    }
    return 1;
}

// 4
static int parent_inodes_valid(CylinderGroup groups[], int g) {
    for (int j = 0; j < INODES_PER_GROUP; ++j) {
        if (!file_used(&groups[g], j)) continue;

        Inode *inode = &groups[g].inodes[j];
        int parent_inode = inode->parent_start >> 7;

        if (parent_inode == g * INODES_PER_GROUP + j || parent_inode > 480) return 0;

        if (parent_inode < 480) {
            Inode *parent = inode_by_global_index(groups, parent_inode);
            int parent_is_dir = (uint8_t)parent->flag_size >> 7;

            if (!inode_in_use(groups, parent_inode) || !parent_is_dir) return 0;
        }
    }
    return 1;
}

// 5
static int names_unique_in_parent(CylinderGroup groups[], int g) {
    for (int j = 0; j < INODES_PER_GROUP; ++j) {
        int second_index = g * INODES_PER_GROUP + j;
        if (!inode_in_use(groups, second_index)) continue;

        Inode *second = inode_by_global_index(groups, second_index);
        int second_parent = second->parent_start >> 7;

        for (int first_index = 0; first_index < second_index; ++first_index) {
            if (!inode_in_use(groups, first_index)) continue;

            Inode *first = inode_by_global_index(groups, first_index);
            int first_parent = first->parent_start >> 7;
            if (first_parent != second_parent) continue;

            if (strncasecmp(first->name, second->name, 5) == 0) return 0;
        }
    }
    return 1;
}

// 6
static int blocks_allocated_exactly_once(CylinderGroup groups[], int g) {
    CylinderGroup *cylinder_group = &groups[g];
    int owners[128] = {0};

    for (int j = 0; j < INODES_PER_GROUP; ++j) {
        if (!file_used(cylinder_group, j)) continue;

        Inode *inode = &cylinder_group->inodes[j];
        int is_dir = (uint8_t)inode->flag_size >> 7;
        if (is_dir) continue;

        int start_block = (uint16_t)(inode->parent_start << 9) >> 9;
        int file_size = (uint8_t)(inode->flag_size << 1) >> 1;
        for (int b = start_block; b < start_block + file_size && b < 128; ++b) owners[b]++;
    }

    if (!block_in_use(cylinder_group, 0)) return 0;

    for (int b = 1; b < 128; ++b) {
        int marked_used = block_in_use(cylinder_group, b);

        if (!marked_used && owners[b] > 0) return 0;
        if (marked_used && owners[b] != 1) return 0;
    }
    return 1;
}

// 7: group index and free counts match the statistics, last 4 inode bits are set
static int group_statistics_match(CylinderGroup groups[], int g) {
    CylinderGroup *cylinder_group = &groups[g];
    for (int k = 60; k < 64; ++k)
        if (!file_used(cylinder_group, k)) return 0;

    uint16_t group_statistics = cylinder_group->group_statistics;
    int group_index = group_statistics >> 13;
    int free_inodes = (uint16_t)(group_statistics << 3) >> 10;
    int free_blocks = (uint16_t)(group_statistics << 9) >> 9;

    uint64_t inode_bits;
    uint64_t block_bits[2];
    memcpy(&inode_bits, cylinder_group->free_inode_bitmap, 8);
    memcpy(block_bits, cylinder_group->free_block_bitmap, 16);

    int actual_free_inodes = 64 - __builtin_popcountll(inode_bits);   // the 4 padding bits are always 1
    int actual_free_blocks = 128 - __builtin_popcountll(block_bits[0]) - __builtin_popcountll(block_bits[1]);

    if (group_index != g || free_inodes != actual_free_inodes || free_blocks != actual_free_blocks) return 0;
    return 1;
}

static int check_passes(int check, CylinderGroup groups[], int group) {
    switch (check) {
        case 1: return inode_states_valid(groups, group);
        case 2: return file_blocks_in_range(groups, group);
        case 3: return directories_have_no_blocks(groups, group);
        case 4: return parent_inodes_valid(groups, group);
        case 5: return names_unique_in_parent(groups, group);
        case 6: return blocks_allocated_exactly_once(groups, group);
        default: return group_statistics_match(groups, group);
    }
}

void fs_mount(char *new_disk_name) {
    FILE *new_fp = fopen(new_disk_name, "r+b");      // r+b: read and write, doesn't erase
    if (new_fp == NULL) {
        fprintf(stderr, "Error: Cannot find disk %s\n", new_disk_name);
        return;
    }

    CylinderGroup groups[NUM_CYLINDER_GROUPS];
    for (int g = 0; g < NUM_CYLINDER_GROUPS; ++g) {
        fseek(new_fp, (long) g * CYLINDER_GROUP_SIZE, SEEK_SET);
        fread(&groups[g], sizeof(CylinderGroup), 1, new_fp);
    }

    int error_code = 0;
    for (int check = 1; check <= 7 && error_code == 0; ++check) {
        for (int g = 0; g < NUM_CYLINDER_GROUPS; ++g) {
            if (check_passes(check, groups, g)) continue;
            error_code = check;
            break;
        }
    }

    if (error_code != 0) {
        fprintf(stderr, "Error: File system in %s is inconsistent (error code: %d)\n", new_disk_name, error_code);
        fclose(new_fp);                              // keep using the previous disk, if any
        return;
    }

    if (disk_fp != NULL) fclose(disk_fp);
    disk_fp = new_fp;
    strncpy(disk_name_buf, new_disk_name, sizeof(disk_name_buf) - 1);
    disk_name = disk_name_buf;
    cwd = 480;
}

int is_mounted(void) {
    if (disk_fp == NULL) {
        fprintf(stderr, "Error: No file system is mounted\n");
        return 0;
    }
    return 1;
}

int block_in_range(Inode *inode, int block_num) {
    int size = (uint8_t)(inode->flag_size << 1) >> 1;
    return block_num >= 0 && block_num < size;
}
int file_used(CylinderGroup* cylinder_group, int inode_index) {
    return cylinder_group->free_inode_bitmap[inode_index / 8] >> (7 - inode_index % 8) & 1;
}

void update_group_statistics(CylinderGroup *cylinder_group, int group) {
    uint64_t inode_bits, block_bits[2];
    memcpy(&inode_bits, cylinder_group->free_inode_bitmap, 8);
    memcpy(block_bits, cylinder_group->free_block_bitmap, 16);

    int free_inodes = 64 - __builtin_popcountll(inode_bits);   // the 4 padding bits are always 1
    int free_blocks = 128 - __builtin_popcountll(block_bits[0]) - __builtin_popcountll(block_bits[1]);
    cylinder_group->group_statistics = (uint16_t)((group << 13) | (free_inodes << 7) | free_blocks);
}