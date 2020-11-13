//
// Created by emerald on 11/10/20.
//

#include "fat8.h"
#include <stdio.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>
#include <stdbool.h>

// typedef
struct VolumeBootRecord;
struct FATRegion;

struct Entry;
struct RootDirectory;

struct Block;
struct DataRegion;

// The fd of the underlying file system
int fileSystemFD = -1;

struct VolumeBootRecord {
    uint32_t magic;
    uint32_t block_size;
    uint32_t max_entries;
} volumeBootRecord;

int readVolumeBootRecord() {
    int e;
    e = lseek(fileSystemFD, VBR_START, SEEK_SET);
    if (e == -1) {
        perror("seek error");
        return -1;
    }

    e = read(fileSystemFD, &volumeBootRecord, sizeof(volumeBootRecord));
    if (e == -1) {
        perror("could not read VBR");
        return -1;
    }
    return 0;
}

struct FATRegion {
    uint8_t fat[MAX_BLOCKS];
} fatRegion;

// Reads FAT from FD into the global
int readFAT() {
    int e;
    e = lseek(fileSystemFD, FAT_REGION_START, SEEK_SET);
    if (e == -1) {
        perror("seek error");
        return -1;
    }

    e = read(fileSystemFD, &fatRegion, sizeof(fatRegion));
    if (e == -1) {
        perror("could not read FAT");
        return -1;
    }
    return 0;
}

// Writes FAT from the global to the FD
int writeFAT() {
    int e;
    e = lseek(fileSystemFD, FAT_REGION_START, SEEK_SET);
    if (e == -1) {
        perror("seek error");
        return -1;
    }

    e = write(fileSystemFD, &fatRegion, sizeof(fatRegion));
    if (e == -1) {
        perror("could not write FAT");
        return -1;
    }
    return 0;
}

struct Entry {
    char fileName[32];
    uint16_t index;
    uint16_t size;
};

struct RootDirectory {
     struct Entry directory[MAX_ENTRIES];
} rootDirectory;

// Reads Root directory from FD into the global
int readRootDirectory() {
    int e;
    e = lseek(fileSystemFD, ROOT_DIRECTORY_START, SEEK_SET);
    if (e == -1) {
        perror("seek error");
        return -1;
    }

    e = read(fileSystemFD, &rootDirectory, sizeof(rootDirectory));
    if (e == -1) {
        perror("could not read root directory");
        return -1;
    }
    return 0;
}

// Writes Root Directory from the global to the FD
int writeRootDirectory() {
    int e;
    e = lseek(fileSystemFD, ROOT_DIRECTORY_START, SEEK_SET);
    if (e == -1) {
        perror("seek error");
        return -1;
    }

    e = write(fileSystemFD, &rootDirectory, sizeof(rootDirectory));
    if (e == -1) {
        perror("could not write root directory");
        return -1;
    }
    return 0;
}

struct Block {
    unsigned char blk[BLOCK_SIZE];
};

int readBlock(int block, struct Block *buf) {
    // TODO: read block
    perror("unimplemented");
    return -1;
}

int writeBlock(int block, char *buf) {
    // TODO: write block
    perror("unimplemented");
    return -1;
}

//struct DataRegion {
//    struct Block data[TOTAL_BLOCKS];
//} dataRegion;

//int readDataRegion() {
//    int e;
//    e = lseek(fileSystemFD, DATA_REGION_START, SEEK_SET);
//    if (e == -1) {
//        perror("seek error");
//        return -1;
//    }
//
//    e = read(fileSystemFD, &dataRegion, sizeof(dataRegion));
//    if (e == -1) {
//        perror("could not read data region");
//        return -1;
//    }
//
//    return 0;
//}

//int writeDataRegion() {
//    int e;
//    e = lseek(fileSystemFD, DATA_REGION_START, SEEK_SET);
//    if (e == -1) {
//        perror("seek error");
//        return -1;
//    }
//
//    e = read(fileSystemFD, &dataRegion, sizeof(dataRegion));
//    if (e == -1) {
//        perror("could not write data region");
//        return -1;
//    }
//
//    return 0;
//}

void fs_visualise() {
    printf("FD: %u\n", fileSystemFD);
    printf("VBR: ");
    printf("%u, %u, %u\n", volumeBootRecord.magic, volumeBootRecord.block_size, volumeBootRecord.max_entries);

    printf("FAT:\n");
    for (int i = 0; i < MAX_BLOCKS; i++) {
        printf("%#02X ", fatRegion.fat[i]);
    }
    printf("\n");

    printf("Root directory:\n");
    for (int i = 0; i < MAX_ENTRIES; i++) {
        struct Entry entry = rootDirectory.directory[i];
        printf("%s, %u, %u\n", entry.fileName, entry.index, entry.size);
    }

    printf("Data region:\n");
    lseek(fileSystemFD, DATA_REGION_START, SEEK_SET);
    for (int i = 0; i < TOTAL_BLOCKS; i++) {
        for (int j = 0; j < BLOCK_SIZE; j++) {
            unsigned char value;
            read(fileSystemFD, &value, 1);
            printf("%X", value);
        }
        printf(" ");
    }
    printf("\n");
}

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
    struct Entry emptyEntry = {
            "", 0, 0
    };
    for (int i = 0; i < MAX_ENTRIES; i++) {
        write(fd, &emptyEntry, sizeof(emptyEntry));
    }

    // Write data region (all zeros)
    char nothing = 0;
    for (int i = 0; i < TOTAL_BLOCKS * BLOCK_SIZE; i++) {
        write(fd, &nothing, sizeof(char));
    }

    // Close FS
    error = close(fd);
    if (error == -1) {
        perror("could not close fs");
        return -1;
    }

    return 0;
}

int mount_fs(char* store_name) {
    int e;

    fileSystemFD = open(store_name, O_RDWR);
    if (fileSystemFD == -1) {
        perror("could not open fs");
        return -1;
    }
    // Populate structs
    e = readVolumeBootRecord();
    if (e == -1 || volumeBootRecord.magic != MAGIC) {
        return -1;
    }

    e = readFAT();
    if (e == -1) {
        return -1;
    }

    e = readRootDirectory();
    if (e == -1) {
        return -1;
    }

//    fs_visualise();

    return 0;
}

int sync_fs() {
    int e;

    e = writeFAT();
    if (e == -1) {
        perror("could not sync fs");
        return -1;
    }

    e = writeRootDirectory();
    if (e == -1) {
        perror("could not sync fs");
        return -1;
    }

    return 0;
}

int umount_fs() {
    int e;
    e = sync_fs();
    if (e == -1) {
        return -1;
    }

    e = close(fileSystemFD);
    if (e == -1) {
        perror("could not close fs");
        return -1;
    }

    return 0;
}