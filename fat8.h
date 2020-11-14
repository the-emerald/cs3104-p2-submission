//
// Created by emerald on 11/10/20.
//

#ifndef CS3104_P2_FAT8_H
#define CS3104_P2_FAT8_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#define MAGIC 0x594d4d45        // Magic ID number
#define BLOCK_SIZE 8            // Size of each block
#define MAX_ENTRIES 16          // Max number of entries in root directory
#define MAX_BLOCKS 254          // Max number of blocks
#define TOTAL_BLOCKS 256        // Max number of blocks, including the unaddressable 0x00 and 0xFF.
#define MAX_FILDES 65535

#define FREE_SPACE 0x00
#define END_SPACE 0xFF

#define VBR_START 0
#define FAT_REGION_START (3*32)
#define ROOT_DIRECTORY_START (FAT_REGION_START + 254)
#define DATA_REGION_START (ROOT_DIRECTORY_START + (MAX_ENTRIES * 36))



int make_fs(char* store_name);
int mount_fs(char* store_name);
int sync_fs();
int umount_fs();

int fs_create(char* name);
int fs_delete(char* name);
int fs_filesize(char* name);

int fs_open(char* name, int mode);
int fs_close(int fildes);
int fs_read(int fildes, void *buf, size_t nbyte);
int fs_write(int fildes, void *buf, size_t nbyte);
int fs_lseek(int fildes, off_t offset);

void fs_visualise();

#endif //CS3104_P2_FAT8_H
