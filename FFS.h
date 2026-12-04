#include <stdio.h>
#include <stdint.h>

#define BLOCK_SIZE 512 // bytes per block
#define BYTES_PER_INODE 1024

#define NUM_BLOCKS 1024 // Total number of blocks in system
#define NUM_GROUPS 8    // Number of cylinder groups

#define BLOCKS_PER_GROUP 128 
#define INODES_PER_GROUP 60
#define DATA_BLOCKS_PER_GROUP 127

#define ROOT_PARENT 480  // Inode 480 is set to be root
#define MAX_FILE_SIZE 127 // 64 Blocks

void fs_mount(char *new_disk_name);
void fs_create(char name[5], int size);
void fs_delete(char name[5]);
void fs_read(char name[5], int block_num);
void fs_write(char name[5], int block_num);
void fs_buff(uint8_t buff[BLOCK_SIZE]);
void fs_ls(void);
void fs_defrag(void);
void fs_cd(char name[5]);


typedef struct __attribute__((packed))
{
    char FS_name[4];
    uint8_t inodes_per_group;
    uint8_t num_groups;
} Superblock;

typedef struct __attribute__((packed))
{
    char name[5];
    uint16_t parent_start; // 9 most significant bits are for parent inode (max 480) and rest 7 are for start block (max 127).
    uint8_t flag_size;    // Most significant bit is isdir flag, rest 7 bits are file_size(max 127).
} Inode;


typedef struct __attribute__((packed))
{
    Superblock sb;
    uint16_t group_statistics; // 3 most significant bits are group index, next 6 bits are number of free inodes, rest 7 are number of free blocks
    uint8_t free_inode_bitmap[8];
    uint8_t free_block_bitmap[16];
    Inode inodes[INODES_PER_GROUP];
} CylinderGroup;

/*
 file size -> how many sectors that this file is going to occupy -> Does it have to be contiguous memory?
 inodes only point to blocks that are currently in use

 parent_inode is the physical address of the

 init CylinderGroups and set the bitmaps for the free_inodes and blocks to 1. once a block needs to be allocated -> assign the block bitmap,
 create an inode (or can init all inodes and then add 60 to the inodes cylindergroup)
*/

// Allows me to split up my work to multiple .c files
extern int cwd;
extern char* disk_name;
extern FILE *disk_fp;

extern uint8_t disk_buffer[512];

#define NUM_CYLINDER_GROUPS 8
#define CYLINDER_GROUP_SIZE (64*1024) // 64 kbs, 1 KB = 1024 bytes

#define DISK_SIZE 524288
#define SUPERBLOCK_SIZE 6 //4 bytes for char, 2 bytes for uint8_t
#define INODE_SIZE 8


int block_in_range(Inode *inode, int block_num);
int file_used(CylinderGroup* cylinder_group, int inode_index);
int get_num_children(int idx);
void update_group_statistics(CylinderGroup *cylinder_group, int group);
int is_mounted(void);