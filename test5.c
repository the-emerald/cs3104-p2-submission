//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include <stdlib.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 5: Mixed-appending multistage write \n");
    e = make_fs("test5.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test5.f8\n");

    e = mount_fs("test5.f8");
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
    e = fs_write(fd, part1, strlen(part1));
    if (e == -1) {
        return -1;
    }

//    printf("--------------------------------\n");
//    fs_visualise();
//    printf("--------------------------------\n");

    e = fs_lseek(fd, -1 * (strlen(part1) - 4));
    if (e == -1) {
        return -1;
    }
    printf("- Seeked %u to -4\n", fd);

    printf("- Written text to %u\n", fd);

    // Write
    char part2[] = "BbBbBbBbBbBbBbBbBb";

    e = fs_write(fd, part2, sizeof(part2));
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd);


    e = fs_close(fd);
    if (e == -1) {
        return -1;
    }
    e = fs_open(name, 0);
    if (e == -1) {
        return -1;
    }
    printf("- Reopened file %u\n", fd);


//    printf("--------------------------------\n");
//    fs_visualise();
//    printf("--------------------------------\n");

    // Read (we can allocate more)
    char* contentCmp = calloc(sizeof(char), sizeof(part1) + sizeof(part2));

    e = fs_read(fd, contentCmp, strlen(part1) -5 + sizeof(part2));
    if (e == -1) {
        return -1;
    }

    printf("- Read from %u\n", fd);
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

//    fs_visualise();

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

    free(contentCmp);
}