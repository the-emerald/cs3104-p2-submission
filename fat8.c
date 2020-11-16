//
// Created by emerald on 11/10/20.
//

#include "fat8.h"
#include <stdio.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>
#include <stdbool.h>
#include <memory.h>

// typedef
struct VolumeBootRecord;
struct FATRegion;
struct Entry;

// The fd of the underlying file system
int fileSystemFD = -1;
bool mounted = false;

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

int findNextFreeBlock() {
    for (int i = 0; i < MAX_BLOCKS; i++) {
        if (fatRegion.fat[i] == 0x00) {
            return i + 1;
        }
    }
    return -1;
}

int findNextFreeBlockExclude(int block) {
    for (int i = 0; i < MAX_BLOCKS; i++) {
        if (i == block - 1) {
            continue;
        }
        if (fatRegion.fat[i] == 0x00) {
            return i + 1;
        }
    }
    return -1;
}

void setFATValue(uint8_t block, uint8_t value) {
    fatRegion.fat[block - 1] = value;
}

uint8_t getFATValue(uint8_t block) {
    return fatRegion.fat[block - 1];
}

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
    char fileName[32];  // 32 bytes
    uint16_t index;     // 2 bytes
    uint16_t size;      // 2 bytes
};

struct RootDirectory {
    struct Entry directory[MAX_ENTRIES];
} rootDirectory;

struct FilDes {
    struct Entry *entry;
    int mode;
    off_t ptr;
};

int fildesUpdateSeek(struct FilDes *fd, off_t value) {
    off_t n = fd->ptr + value;
    if (n < 0 || n > fd->entry->size) {
        perror("seek out of bounds");
        return -1;
    }
    fd->ptr = n;
    return 0;
}

struct RootDirectoryMetaData {
    struct FilDes fds[MAX_FILDES];   // For now u16 max number of fds
} rootDirectoryMetaData;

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

struct Entry *findEntry(const char *name);

void setupSeeker(const struct FilDes *fd, int *previousBlock, int *currentBlock, int *seeker);

int copyReadBlock(void *bufDest, char *bufSrc, size_t pos, size_t remaining, size_t offset, size_t i);

int copyWriteBlock(void *bufSrc, void *bufDest, size_t pos, size_t remaining, size_t offset, size_t i);

struct Entry *findEntry(const char *name) {
    struct Entry *entry = NULL;
    for (int i = 0; i < MAX_ENTRIES; i++) {
        if (strcmp(name, rootDirectory.directory[i].fileName) == 0) {
            entry = &rootDirectory.directory[i];
            break;
        }
    }
    return entry;
}

int readBlock(int block, char *buf) {
    int e;
    if (!mounted) {
        perror("not mounted");
        return -1;
    }
    if (block < 0 || block > MAX_BLOCKS) {     // Range is 0..MAX_BLOCKS
        perror("index out of bounds");
        return -1;
    }

    e = lseek(fileSystemFD, DATA_REGION_START + (block * BLOCK_SIZE), SEEK_SET);
    if (e == -1) {
        perror("could not seek to block");
        return -1;
    }

    e = read(fileSystemFD, buf, BLOCK_SIZE);
    if (e == -1) {
        perror("could not read from fs");
        return -1;
    }

    return 0;
}

int writeBlock(int block, char *buf) {
    int e;
    if (!mounted) {
        perror("not mounted");
        return -1;
    }
//    fs_visualise();
    if (block < 0 || block > MAX_BLOCKS) {     // Range is 0..MAX_BLOCKS
        perror("index out of bounds");
        return -1;
    }
//    fs_visualise();

    off_t offset = DATA_REGION_START + (block * BLOCK_SIZE);
//    printf("%ld", offset);

    e = lseek(fileSystemFD, offset, SEEK_SET);
    if (e == -1) {
        perror("could not seek to block");
        return -1;
    }
//    fs_visualise();

    e = write(fileSystemFD, buf, BLOCK_SIZE);
    if (e == -1) {
        perror("could not write to fs");
        return -1;
    }
//    fs_visualise();
    return 0;
}

void fs_visualise() {
    printf("FD: %u\n", fileSystemFD);
    printf("VBR: ");
    printf("%u, %u, %u\n", volumeBootRecord.magic, volumeBootRecord.block_size, volumeBootRecord.max_entries);

    printf("FAT:\n");
    for (int i = 0; i < MAX_BLOCKS; i++) {
        printf("%02X ", fatRegion.fat[i]);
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
            printf("%02X", value);
        }
        printf(" ");
    }
    printf("\n");
}

int make_fs(char *store_name) {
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

    printf("%lu\n", sizeof(vbr));

    // Write FAT region
    struct FATRegion fat = {};
    write(fd, &fat, sizeof(fat));

    printf("%lu\n", sizeof(fat));

    // Write root directory
    struct Entry emptyEntry = {
            "", 0, 0
    };
    for (int i = 0; i < MAX_ENTRIES; i++) {
        write(fd, &emptyEntry, sizeof(emptyEntry));
    }

    printf("%lu*%u\n", sizeof(emptyEntry), MAX_ENTRIES);

    // Write data region (all zeros)
    char nothing = 0;
    for (int i = 0; i < TOTAL_BLOCKS * BLOCK_SIZE; i++) {
        write(fd, &nothing, sizeof(char));
    }
    printf("%lu*%u*%u\n", sizeof(char), TOTAL_BLOCKS, BLOCK_SIZE);


    // Close FS
    error = close(fd);
    if (error == -1) {
        perror("could not close fs");
        return -1;
    }

    return 0;
}

int mount_fs(char *store_name) {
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

    // Set up FDs
    for (int i = 0; i < MAX_FILDES; i++) {
        rootDirectoryMetaData.fds[i].entry = NULL;
        rootDirectoryMetaData.fds[i].mode = -1;
        rootDirectoryMetaData.fds[i].ptr = 0;
    }

    mounted = true;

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

    // Teardown up FD cache
    for (int i = 0; i < MAX_FILDES; i++) {
        rootDirectoryMetaData.fds[i].entry = NULL;
        rootDirectoryMetaData.fds[i].mode = -1;
        rootDirectoryMetaData.fds[i].ptr = 0;
    }

    mounted = false;

    return 0;
}

int fs_create(char *name) {
    int e;
    if (strlen(name) + 1 > 32) {
        perror("file name exceeds length limit");
        return -1;
    }

    for (int i = 0; i < MAX_ENTRIES; i++) {
        if (strcmp(rootDirectory.directory[i].fileName, name) == 0) {
            // if names match
            e = fs_delete(name);
            if (e == -1) {
                perror("could not create file");
                return -1;
            }
            break;
        }
    }

    // Find available entry in root directory
    int nextFree = -1;
    for (int i = 0; i < MAX_ENTRIES; i++) {
        if (strcmp(rootDirectory.directory[i].fileName, "") == 0) {
            nextFree = i;
            break;
        }
    }
    if (nextFree == -1) {
        perror("no more root directory space available");
        return -1;
    }

    // Copy file name to root directory
    strcpy(rootDirectory.directory[nextFree].fileName, name);

    // Now "open" the file we just made
    int fd = -1;

    // Find first available fd
    for (int i = 0; i < MAX_FILDES; i++) {
        if (rootDirectoryMetaData.fds[i].entry == NULL) {
            // Set up FD
            rootDirectoryMetaData.fds[i].entry = &rootDirectory.directory[nextFree];
            rootDirectoryMetaData.fds[i].mode = 1;
            fd = i;
            break;
        }
    }

    if (fd == -1) {
        // This really shouldn't happen.
        perror("out of fd slots");
        return -1;
    }

    return fd;
}

int fs_delete(char *name) {
    int e;
    // Find the file
    struct Entry *entry = findEntry(name);
    if (entry == NULL) {
        perror("file does not exist");
        return -1;
    }

    // Check if there are any FDs pointing to it
    for (int i = 0; i < MAX_FILDES; i++) {
        if (rootDirectoryMetaData.fds[i].entry == entry) {
            perror("file in use, cannot delete");
            return -1;
        }
    }

    // If not, we can nuke it.
    char blank[BLOCK_SIZE];
    memset(blank, 0, BLOCK_SIZE);

    int block = entry->index;

    do {
        e = writeBlock(block, blank);
        if (e == -1) {
            perror("could not write to block");
            return -1;
        }

        int tempBlock = block;
        block = getFATValue(block);
        setFATValue(tempBlock, FREE_BLOCK);
    } while (block != END_BLOCK);

    // Clean up root directory
    entry->index = 0;
    entry->size = 0;
    memset(entry->fileName, 0, 32);

    return 0;
}

int fs_open(char *name, int mode) {
    if (mode != 0 && mode != 1) {
        perror("invalid mode");
        return -1;
    }

    // Check if name exists
    struct Entry *entry = findEntry(name);
    if (entry == NULL) {
        perror("file not found");
        return -1;
    }

    // Find open FD
    int fd = -1;
    // Find first available fd
    for (int i = 0; i < MAX_ENTRIES; i++) {
        if (rootDirectoryMetaData.fds[i].entry == NULL) {
            // Set up FD
            rootDirectoryMetaData.fds[i].entry = entry;
            rootDirectoryMetaData.fds[i].mode = mode;
            fd = i;
            break;
        }
    }

    if (fd == -1) {
        // This really shouldn't happen.
        perror("out of fd slots");
        return -1;
    }

    return fd;
}

int fs_close(int fildes) {
    // Check if FD exists
    struct FilDes *fd = &rootDirectoryMetaData.fds[fildes];
    if (fd->entry == NULL) {
        perror("fd does not exist");
        return -1;
    }

    // Close the FD
    fd->entry = NULL;
    fd->mode = -1;
    fd->ptr = 0;

    return 0;
}

size_t blocksRequired(size_t nbyte) {
    return (nbyte + BLOCK_SIZE - 1) / BLOCK_SIZE;
}

int fs_read(int fildes, void *buf, size_t nbyte) {
    int e;
    struct FilDes *fd = &rootDirectoryMetaData.fds[fildes];
    if (fd->entry == NULL) {
        perror("fd does not exist");
        return -1;
    }

    // seek to block
    int previousBlock;
    int currentBlock = fd->entry->index;
    int seeker = 0;

    setupSeeker(fd, &previousBlock, &currentBlock, &seeker);

    size_t blocks = blocksRequired(nbyte);

    // set up tracking pointers
    size_t pos = 0;
    size_t remaining = nbyte;

    size_t offset = (size_t) (fd->ptr - seeker);

    // buffer
    char blockBuffer[BLOCK_SIZE];

    for (size_t i = 0; i < blocks; i++) {
        int diff;
        e = readBlock(currentBlock, blockBuffer);
        if (e == -1) {
            perror("could not read block");
            return -1;
        }

        diff = copyReadBlock(buf, blockBuffer, pos, remaining, offset, i);

        pos += diff;
        remaining -= diff;
//        printf("%u: %s\n", currentBlock, blockBuffer);
        currentBlock = getFATValue(currentBlock);
    }
    return 0;
}

int copyReadBlock(void *bufDest, char *bufSrc, size_t pos, size_t remaining, size_t offset, size_t i) {
    int diff;
    if (remaining < BLOCK_SIZE) {
//            printf("a");
        // <8 bytes remaining, can't copy all bytes
        memcpy(bufDest + pos, bufSrc, remaining);

        // advance pointers
        diff = (BLOCK_SIZE - remaining);
    } else if (i == 0 && offset < BLOCK_SIZE) {
//            printf("b");
        // starting block may not be aligned, copy with offset into buffer
        memcpy(bufDest + pos, bufSrc + offset, BLOCK_SIZE - offset);

        // advance pointers
        diff = (BLOCK_SIZE - offset);
    } else {
//            printf("c");
        // enough bytes
        memcpy(bufDest + pos, bufSrc, BLOCK_SIZE);

        // advance pointers
        diff = BLOCK_SIZE;

    }
    return diff;
}


int fs_write(int fildes, void *buf, size_t nbyte) {
    int e;
    struct FilDes *fd = &rootDirectoryMetaData.fds[fildes];
    if (fd->entry == NULL) {
        perror("fd does not exist");
        return -1;
    }
    // size count
    int sizeDifference = 0;
    bool countSize = false;

    // Calculate number of blocks needed
    size_t blocks = blocksRequired(nbyte);

    // seek to the appropriate block
    int previousBlock = FREE_BLOCK;
    int currentBlock = fd->entry->index;
    int seeker = 0;

    if (currentBlock != FREE_BLOCK) {
        // don't seek if we're empty file
        setupSeeker(fd, &previousBlock, &currentBlock, &seeker);
    }

    switch (currentBlock) {
        case FREE_BLOCK:
            // empty file, init needed
            currentBlock = findNextFreeBlock();
            if (currentBlock == -1) {
                perror("out of free space");
                return -1;
            }
            fd->entry->index = currentBlock;
            countSize = true;
            break;

        case END_BLOCK:
            // end block, need to extend
            currentBlock = findNextFreeBlock();
            if (currentBlock == -1) {
                perror("out of free space");
                return -1;
            }
            setFATValue(previousBlock, currentBlock);
            break;
        default:
            break;
    }

    // set up buffer
    char blockBuffer[BLOCK_SIZE];
    size_t pos = 0;
    size_t remaining = nbyte;

    size_t offset = (size_t) (fd->ptr - seeker);

    // for each block
    for (size_t i = 0; i < blocks; i++) {
        int diff;

        // copy buffer
        e = readBlock(currentBlock, blockBuffer);
        if (e == -1) {
            perror("could not read block");
            return -1;
        }

        if (getFATValue(currentBlock) == FREE_BLOCK) {
            // if block is end, then count non-zeros
            countSize = true;
            for (size_t s = 0; s < BLOCK_SIZE; s++) {
                if (blockBuffer[s] != 0) {
                    sizeDifference -= 1;
                }
            }
        }

        diff = copyWriteBlock(buf, blockBuffer, pos, remaining, offset, i);

        fd->ptr += diff;
        pos += diff;
        remaining -= diff;
        if (countSize) {
            sizeDifference += diff;
        }
//        printf("\n%u, %d: %s\n", currentBlock, diff, blockBuffer);
        e = writeBlock(currentBlock, blockBuffer);
        if (e == -1) {
            perror("could not write to block");
            return -1;
        }

        if (currentBlock == 0xF3 || currentBlock == 0xF4 || currentBlock == 0xF5 || currentBlock == 0xF6) {
//            printf("gotit\n");
        }

        previousBlock = currentBlock;
//        printf("cur %X\n", currentBlock);
        // find next free block
        if (getFATValue(currentBlock) == FREE_BLOCK || getFATValue(currentBlock) == END_BLOCK) {
            currentBlock = findNextFreeBlockExclude(previousBlock);
            if (currentBlock == -1) {
                perror("out of free space");
                // out of space. to make sure the FS is still usable, bail out and set this block to 0xFF
                setFATValue(previousBlock, END_BLOCK);
                return -1;
            }
        } else {
            currentBlock = getFATValue(currentBlock);
        }

//        printf("nxt %X\n\n", currentBlock);

        if (i == blocks - 1) {
            // if last block: 0xFF
            setFATValue(previousBlock, END_BLOCK);
        } else {
            // write as normal
            setFATValue(previousBlock, currentBlock);
        }

        fs_visualise();
    }

    // Update file size
    fd->entry->size += sizeDifference;

    return 0;

}

int copyWriteBlock(void *bufSrc, void *bufDest, size_t pos, size_t remaining, size_t offset, size_t i) {
    int diff;
    if (remaining < BLOCK_SIZE) {
//            printf("a");
        // <8 bytes remaining, can't copy all bytes
        memcpy(bufDest, bufSrc + pos, remaining);

        // advance pointers
        diff = remaining;
    } else if (i == 0 && offset < BLOCK_SIZE) {
//            printf("b");
        // starting block may not be aligned, copy with offset into buffer
        memcpy(bufDest + offset, bufSrc + pos, BLOCK_SIZE - offset);

        // advance pointers
        diff = (BLOCK_SIZE - offset);
    } else {
//            printf("c");
        // enough bytes
        memcpy(bufDest, bufSrc + pos, BLOCK_SIZE);

        // advance pointers
        diff = BLOCK_SIZE;
    }
    return diff;
}


void setupSeeker(const struct FilDes *fd, int *previousBlock, int *currentBlock, int *seeker) {
    while (true) {
        if (fd->ptr - (*seeker) < BLOCK_SIZE) {
            // Right place to start!
            break;
        }

        // Advance to next
        (*previousBlock) = (*currentBlock);
        (*currentBlock) = getFATValue((*currentBlock));
        (*seeker) += BLOCK_SIZE;
    }
}

int fs_lseek(int fildes, off_t offset) {
    int e;

    struct FilDes *fd = &rootDirectoryMetaData.fds[fildes];
    if (fd->entry == NULL) {
        perror("fd does not exist");
        return -1;
    }

//    printf("> %ld :%ldu\n", fd->ptr, offset);
    e = fildesUpdateSeek(fd, offset);
    if (e == -1) {
        return -1;
    }

    return 0;
}

int fs_filesize(char *name) {
    struct Entry *entry = findEntry(name);
    if (entry == NULL) {
        perror("file not found");
        return -1;
    }

    return entry->size;
}
