//
// Created by emerald on 11/10/20.
//

#include "fat8.h"
#include <stdio.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>


struct VolumeBootRecord {
    uint32_t magic;
    uint32_t block_size;
    uint32_t max_entries;
};

struct FATRegion {
    // TODO: define FAT
    uint8_t fat[MAX_BLOCKS];
};

struct RootDirectory {
    unsigned char directory[MAX_ENTRIES * 36];
};

struct DataRegion {
    unsigned char data[BLOCK_SIZE * MAX_BLOCKS];
};

int make_fs(char* store_name) {
    int error;

    // Create FS file
    int fd = creat(store_name, 0666);
    if (fd == -1) {
        perror("could not create fs");
        return -1;
    }

    // Write Volume Boot Record
    struct VolumeBootRecord vbr = {
            MAGIC, BLOCK_SIZE, MAX_ENTRIES
    };
    write(fd, &vbr, sizeof(vbr));

    // Write FAT region
    struct FATRegion fat = {};
    write(fd, &fat, sizeof(fat));

    // Write root directory
    struct RootDirectory rd = {};
    write(fd, &rd, sizeof(rd));

    // Write data region
    struct DataRegion dr = {};
    write(fd, &dr, sizeof(dr));

    // Close FS
    error = close(fd);
    if (error == -1) {
        perror("could not close fs");
        return -1;
    }

    return 0;
}
