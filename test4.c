//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include <stdlib.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 4: Multistage write \n");
    e = make_fs("test4.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test4.f8\n");

    e = mount_fs("test4.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS\n");

    // Create file
    char name[] = "one";
    int fd = fs_create(name);
    if (fd == -1) {
        return -1;
    }
    printf("- Created empty file 'one' with FD %u\n", e);

    // Write
    char part1[] = "AaAaAaAaAa";

    // Do not write the \0!
    e = fs_write(fd, part1, sizeof(part1) - 1);
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd);

    // Write
    char part2[] = "BbBbBbBbBb";

    e = fs_write(fd, part2, sizeof(part2));
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd);


    e = fs_lseek(fd, -1 * (sizeof(part1) - 1 + sizeof(part2)));
    if (e == -1) {
        return -1;
    }
    printf("- Seeked %u to 0\n", fd);

    // Read
    char* contentCmp = calloc(sizeof(char), sizeof(part1) - 1 + sizeof(part2));

    e = fs_read(fd, contentCmp, sizeof(part1) + sizeof(part2));
    if (e == -1) {
        return -1;
    }

    printf("- Read from %u\n", fd);

    printf("IN:  %s%s\n", part1, part2);
    printf("OUT: %s\n", contentCmp);

    e = fs_close(fd);
    if (e == -1) {
        return -1;
    }
    printf("- Closed file %u\n", e);

    // Check sizes
    e = fs_filesize(name);
    if (e == -1) {
        return -1;
    }

    printf("- File size of 'one' is %u\n", e);

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

    free(contentCmp);
}