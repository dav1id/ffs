#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <math.h>
#include <ctype.h>
#include "FFS.h"

static uint8_t buffer[BLOCK_SIZE];

int current_dir = ROOT_PARENT; // current_dir is local, so make sure to update current_group regularly

int disk_fd = -1;
CylinderGroup cylGroups[NUM_GROUPS];
static CylinderGroup current_group;

// Bitmap Helpers, pos is the position within the byte
static int get_val_at_pos(uint8_t byte, int pos)
{
    return (byte >> pos) & 1;
}
// val is either 0 or 1 
static uint8_t set_val_at_pos(uint8_t byte, int pos, int val)
{
    if (val == 0)
        return byte & ~(1 << pos);
    return byte | (1 << pos);
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (!fp)
    {
        fprintf(stderr, "Error: Cannot open input file %s\n", argv[1]);
        return 1;
    }

    memset(buffer, 0, BLOCK_SIZE);

    char line[2048];
    int line_num = 0;

    while (fgets(line, sizeof(line), fp))
    {
        line_num++;

        // remove \n
        line[strcspn(line, "\n")] = '\0';

        // skip fully empty lines
        if (strlen(line) == 0)
        {
            continue;
        }

        char cmd;
        if (sscanf(line, " %c", &cmd) != 1)
        {
            continue;
        }
        if (cmd == 'M')
        {
            char disk[256];
            if (sscanf(line, " M %s", disk) != 1)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            fs_mount(disk);
        }
        else if (cmd == 'C')
        {
            char name[256];
            int size;
            if (sscanf(line, " C %s %d", name, &size) != 2)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            if (strlen(name) > 5 || size < 0 || size > DATA_BLOCKS_PER_GROUP)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            char name5[5];
            memset(name5, 0, 5);
            strncpy(name5, name, 5);
            fs_create(name5, size);
        }
        else if (cmd == 'D')
        {
            char *after_d = line;
            while (*after_d && *after_d != 'D' && *after_d != 'd')
                after_d++;
            if (*after_d)
                after_d++; 

            // skip spcaes
            while (*after_d == ' ' || *after_d == '\t')
                after_d++;

            if (*after_d == '\0')
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }

            char name[256] = {0};
            if (sscanf(after_d, "%255s", name) != 1 || strlen(name) == 0 || strlen(name) > 5)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }

            char name5[5];
            memset(name5, 0, 5);
            strncpy(name5, name, 5);
            fs_delete(name5);
        }
        else if (cmd == 'R')
        {
            char name[256];
            int block_num;
            if (sscanf(line, " R %s %d", name, &block_num) != 2)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            if (strlen(name) > 5 || strlen(name) == 0 || block_num < 0 || block_num > 127)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            char name5[5];
            memset(name5, 0, 5);
            strncpy(name5, name, 5);
            fs_read(name5, block_num);
        }
        else if (cmd == 'W')
        {
            char name[256];
            int block_num;
            if (sscanf(line, " W %s %d", name, &block_num) != 2)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            if (strlen(name) > 5 || strlen(name) == 0 || block_num < 0 || block_num > 127)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            char name5[5];
            memset(name5, 0, 5);
            strncpy(name5, name, 5);
            fs_write(name5, block_num);
        }

        else if (cmd == 'B')
        {
            char *b_pos = line;
            while (*b_pos == ' ' || *b_pos == '\t')
                b_pos++;

            if (*b_pos != 'B' && *b_pos != 'b')
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }

            b_pos++; 

            if (*b_pos != ' ' && *b_pos != '\t' && *b_pos != '\0')
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }

            while (*b_pos == ' ' || *b_pos == '\t')
                b_pos++;
            if (*b_pos == '\0')
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            int len = strlen(b_pos);
            if (len > BLOCK_SIZE)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            uint8_t temp_buff[BLOCK_SIZE];
            memset(temp_buff, 0, BLOCK_SIZE);
            memcpy(temp_buff, b_pos, len);
            fs_buff(temp_buff);
        }
        else if (cmd == 'L')
        {
            char extra[256];
            if (sscanf(line, " L %s", extra) == 1)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            fs_ls();
        }
        else if (cmd == 'O')
        {

            char extra[256];
            if (sscanf(line, " O %s", extra) == 1)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            fs_defrag();
        }
        else if (cmd == 'Y')
        {
            char name[256] = {0};
            char extra[256] = {0};
            int count = sscanf(line, " Y %255s %255s", name, extra);
            if (count == 2)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            if (count != 1 || strlen(name) == 0)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            if (strlen(name) > 5)
            {
                fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
                continue;
            }
            char name5[5] = {0};
            strncpy(name5, name, 5);
            fs_cd(name5);
        }
        else
        {
            fprintf(stderr, "Command Error: %s, %d\n", argv[1], line_num);
        }
    }

    fclose(fp);
    if (disk_fd >= 0)
    {
        close(disk_fd);
    }
    return 0;
}