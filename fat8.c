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

struct VolumeBootRecord;
struct FATRegion;
struct Entry;

// The fd of the underlying file system
int fileSystemFD = -1;
// Whether the file system has been mounted
bool mounted = false;

/**
 * Holds parameters about the file system
 */
struct VolumeBootRecord {
    uint32_t magic;
    uint32_t block_size;
    uint32_t max_entries;
} volumeBootRecord;

/**
 * Reads the Volume Boot Record (VBR) from memory into the global struct.
 * @return 0 on success, -1 on error
 */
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

/**
 * Holds the File Allocation Table for the file system
 */
struct FATRegion {
    uint8_t fat[MAX_BLOCKS];
} fatRegion;

/**
 * Find the next free block available in the FAT
 * @return A free block on success, -1 on failure (i.e. all blocks full)
 */
int findNextFreeBlock() {
    for (int i = 0; i < MAX_BLOCKS; i++) {
        if (fatRegion.fat[i] == 0x00) {
            return i + 1;
        }
    }
    return -1;
}

/**
 * Find the next free block available in the FAT
 * @param block is a block to ignore while searching, even if that block is available
 * @return A free block on success, -1 on failure
 */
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

/**
 * Set the FAT value of a block
 * @param block
 * @param value is the value to set the block to (i.e. the
 */
void setFATValue(uint8_t block, uint8_t value) {
    fatRegion.fat[block - 1] = value;
}

/**
 * Get the FAT value of a block
 * @param block
 * @return the value of the block
 */
uint8_t getFATValue(uint8_t block) {
    return fatRegion.fat[block - 1];
}

/**
 * Reads the FAT from the global file descriptor.
 * @return 0 on success, -1 on failure.
 */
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

/**
 * Writes the FAT into the global file descriptor
 * @return 0 on success, -1 on failure
 */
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

/**
 * An entry in the root directory of the file system.
 */
struct Entry {
    char fileName[32];  // 32 bytes
    uint16_t index;     // 2 bytes
    uint16_t size;      // 2 bytes
};

/**
 * The entire root directory of the file system
 */
struct RootDirectory {
    struct Entry directory[MAX_ENTRIES];
} rootDirectory;

/**
 * A file descriptor which can be used to read/write to the file system.
 */
struct FilDes {
    struct Entry *entry;
    int mode;
    off_t ptr;
};

/**
 * Updates the seek head of a file descriptor
 * @param fd is the file descriptor.
 * @param value is the offset to move it by
 * @return 0 on success, -1 on failure.
 */
int fildesUpdateSeek(struct FilDes *fd, off_t value) {
    off_t n = fd->ptr + value;
    if (n < 0 || n > fd->entry->size) {
        perror("seek out of bounds");
        return -1;
    }
    fd->ptr = n;
    return 0;
}

/**
 * Metadata struct for root directory operations
 */
struct RootDirectoryMetaData {
    struct FilDes fds[MAX_FILDES];   // For now u16 max number of fds
} rootDirectoryMetaData;

/**
 * Reads root directory from global file descriptor
 * @return 0 on success, -1 on failure.
 */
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

/**
 * Writes root directory to global file descriptor
 * @return 0 on success, -1 on failure.
 */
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

/**
 * Find an entry in the root directory.
 * @param name to check against
 * @return pointer to struct with specified name, or NULL if it cannot be found.
 */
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

/**
 * Read a block into buffer.
 * @param block number to read
 * @param buf is the buffer to write into
 * @return 0 on success, -1 on failure
 */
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

/**
 * Write a block into buffer.
 * @param block number to write
 * @param buf is the buffer to read from
 * @return 0 on success, -1 on failure
 */
int writeBlock(int block, char *buf) {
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
    e = write(fileSystemFD, buf, BLOCK_SIZE);
    if (e == -1) {
        perror("could not write to fs");
        return -1;
    }
    return 0;
}

/**
 * Prints a visualisation of the file system. Handy for debugging!
 */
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

/**
 * Initialise a file system.
 * @param store_name is the name to write the file system as.
 * @return 0 on success, -1 on failure
 */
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

/**
 * Mount a file system, readying it for use.
 * @param store_name is the name of the file system
 * @return 0 on success, -1 on failure
 */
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

/**
 * Synchronise the file system, making sure all metadata is written back to the file.
 * @return 0 on success, -1 on failure
 */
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

/**
 * Unmounts the file system, cleaning up any metadata.
 * It is undefined behaviour to use any open file descriptors after the file system has been unmounted.
 * @return 0 on success, -1 on failure
 */
int umount_fs() {
    int e;
    if (!mounted) {
        perror("nothing was mounted!");
        return -1;
    }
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

/**
 * Create a file on the file system.
 * @param name of the file to be created. If the file already exists, it will be deleted.
 * @return 0 on success, -1 on failure.
 */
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

/**
 * Delete a file from the file system.
 * @param name of the file to delete
 * @return 0 on success, -1 on failure.
 */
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

/**
 * Open a file in the file system.
 * @param name of the file
 * @param mode of opening (0 for read, 1 for write)
 * @return file descriptor on success, -1 on failure.
 */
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

/**
 * Close a file descriptor
 * @param fildes is the file descriptor to close
 * @return 0 on success, -1 on failure
 */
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

/**
 * Calculate the number of blocks required
 * @param nbyte is the number of bytes to read/write
 * @return number of blocks required
 */
size_t blocksRequired(size_t nbyte) {
    return (nbyte + BLOCK_SIZE - 1) / BLOCK_SIZE;
}

/**
 * Read from a file descriptor
 * @param fildes is the file descriptor
 * @param buf is the buffer to write into
 * @param nbyte is the number of bytes to read
 * @return 0 on success, -1 on failure
 */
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

    // buffer
    char blockBuffer[BLOCK_SIZE];
    size_t pos = 0;
    size_t remaining = nbyte;
    size_t offset = (size_t) (fd->ptr - seeker);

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
        currentBlock = getFATValue(currentBlock);
    }
    return 0;
}

/**
 * Copy a block into a buffer
 * @param bufDest is the buffer destination
 * @param bufSrc is the buffer source
 * @param pos is the position on the source to offset from
 * @param remaining number of bytes to copy
 * @param offset offset alignment for the first block
 * @param i block number
 * @return number of bytes written
 */
int copyReadBlock(void *bufDest, char *bufSrc, size_t pos, size_t remaining, size_t offset, size_t i) {
    int diff;
    if (remaining < BLOCK_SIZE) {
        // <8 bytes remaining, can't copy all bytes
        memcpy(bufDest + pos, bufSrc, remaining);
        diff = (BLOCK_SIZE - remaining);
    } else if (i == 0 && offset < BLOCK_SIZE) {
        // starting block may not be aligned, copy with offset into buffer
        memcpy(bufDest + pos, bufSrc + offset, BLOCK_SIZE - offset);
        diff = (BLOCK_SIZE - offset);
    } else {
        // enough bytes
        memcpy(bufDest + pos, bufSrc, BLOCK_SIZE);
        diff = BLOCK_SIZE;

    }
    return diff;
}

/**
 * Write to a file descriptor
 * @param fildes is the file descriptor
 * @param buf is the buffer to read from
 * @param nbyte is the number of bytes to write
 * @return 0 on success, -1 on failure
 */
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
            countSize = true;
        } else if (getFATValue(currentBlock) == END_BLOCK) {
            // if block is end, then count non-zeros
            countSize = true;
            if (i != 0) {
                // only count non-zeros if we're not the
                for (size_t s = 0; s < BLOCK_SIZE; s++) {
                    if (blockBuffer[s] != 0) {
                        sizeDifference -= 1;
                    }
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

        e = writeBlock(currentBlock, blockBuffer);

        if (e == -1) {
            perror("could not write to block");
            return -1;
        }

        previousBlock = currentBlock;

        // find next free block
        if (getFATValue(currentBlock) == FREE_BLOCK || getFATValue(currentBlock) == END_BLOCK) {
            currentBlock = findNextFreeBlockExclude(previousBlock);
            if (currentBlock == -1) {
                perror("out of free space");
                // out of space. to make sure the FS is still usable, bail out and set this block to 0xFF
                setFATValue(previousBlock, END_BLOCK);
                fd->entry->size += sizeDifference;
                return -1;
            }
        } else {
            currentBlock = getFATValue(currentBlock);
        }

        if (i == blocks - 1) {
            // if last block: 0xFF
            setFATValue(previousBlock, END_BLOCK);
        } else {
            // write as normal
            setFATValue(previousBlock, currentBlock);
        }
    }

    // Update file size
    fd->entry->size += sizeDifference;

    return 0;
}

/**
 * Copy a buffer into a block
 * @param bufDest is the buffer destination
 * @param bufSrc is the buffer source
 * @param pos is the position on the source to offset from
 * @param remaining number of bytes to copy
 * @param offset alignment for the first block
 * @param i is the block number
 * @return number of bytes written
 */
int copyWriteBlock(void *bufSrc, void *bufDest, size_t pos, size_t remaining, size_t offset, size_t i) {
    int diff;
    if (remaining < BLOCK_SIZE) {
        // <8 bytes remaining, can't copy all bytes
        memcpy(bufDest, bufSrc + pos, remaining);
        diff = remaining;
    } else if (i == 0 && offset < BLOCK_SIZE) {
        // starting block may not be aligned, copy with offset into buffer
        memcpy(bufDest + offset, bufSrc + pos, BLOCK_SIZE - offset);
        diff = (BLOCK_SIZE - offset);
    } else {
        // enough bytes
        memcpy(bufDest, bufSrc + pos, BLOCK_SIZE);
        diff = BLOCK_SIZE;
    }
    return diff;
}

/**
 * Set up the seeker for reading and writing
 * @param fd is the file directory
 * @param previousBlock is the previous block in the chain
 * @param currentBlock is the current block
 * @param seeker is the location of the pointer
 */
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

/**
 * Seek a file descriptor
 * @param fildes is the file descriptor
 * @param offset is the number of bytes to offset from the current pointer
 * @return 0 on success, -1 on failure
 */
int fs_lseek(int fildes, off_t offset) {
    int e;
    struct FilDes *fd = &rootDirectoryMetaData.fds[fildes];
    if (fd->entry == NULL) {
        perror("fd does not exist");
        return -1;
    }
    e = fildesUpdateSeek(fd, offset);
    if (e == -1) {
        return -1;
    }
    return 0;
}

/**
 * Check size of a file in the file system
 * @param name of the file to check
 * @return size of the file on success, -1 on failure
 */
int fs_filesize(char *name) {
    struct Entry *entry = findEntry(name);
    if (entry == NULL) {
        perror("file not found");
        return -1;
    }

    return entry->size;
}
