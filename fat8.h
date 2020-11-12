//
// Created by emerald on 11/10/20.
//

#ifndef CS3104_P2_FAT8_H
#define CS3104_P2_FAT8_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#define MAGIC 0x594d4d45
#define BLOCK_SIZE 8
#define MAX_ENTRIES 16
#define MAX_BLOCKS 254


int make_fs(char* store_name);
int mount_fs(char* store_name);
int sync_();
int umount_fs();

int fs_create(char* name);
int fs_delete(char* name);
int fs_filesize(char* name);

int fs_open(char* name, int mode);
int fs_close(int fildes);
int fs_read(int fildes, void *buf, size_t nbyte);
int fs_write(int fildes, void *buf, size_t nbyte);
int fs_lseek(int fildes, off_t offset);

#endif //CS3104_P2_FAT8_H
