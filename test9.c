//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include <stdlib.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 9: Failing 2\n");
    e = umount_fs();
    if (e == -1) {
        printf("- Attempted to unmounted a file system that hasn't been mounted!\n");
    }

    e = make_fs("test9.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test9.f8\n");

    e = mount_fs("test9.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS\n");

    // Make a test file
    char name[] = "one";
    int fd = fs_create(name);
    if (fd == -1) {
        return -1;
    }
    printf("- Created file 'one'.\n");

    char sampleContent[] = "short string";
    e = fs_write(fd, sampleContent, sizeof(sampleContent));
    if (e == -1) {
        return -1;
    }

    e = fs_lseek(fd, 99);
    if (e == -1) {
        printf("- Could not seek +99 in %u\n", fd);
    }

    e = fs_lseek(fd, -1 * 99);
    if (e == -1) {
        printf("- Could not seek -99 in %u\n", fd);
    }

    e = fs_lseek(fd, -1 * sizeof(sampleContent));
    if (e == -1) {
        return -1;
    }

    char* oversized = calloc(sizeof(char), sizeof(sampleContent) + 10);

    e = fs_read(fd, oversized, sizeof(sampleContent) + 10);
    if (e == -1) {
        printf("- Could not read over size of file\n");
    }

    printf("%s\n", oversized);

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

//    free(checkTwo);
//    free(checkThree);
}