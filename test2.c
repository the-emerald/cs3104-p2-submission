//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 2: Create file, write, read\n");
    e = make_fs("test2.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test2.f8\n");

    e = mount_fs("test2.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS\n");

    // Create file
    char* name = "qwerty";
    int fd = fs_create(name);
    if (fd == -1) {
        return -1;
    }
    printf("- Created empty file 'qwerty' with FD %u\n", e);

    // Write
    char* content = "the quick brown fox jumped over the lazy dog";
    e = fs_write(fd, content, strlen(content));
    if (e == -1) {
        return -1;
    }

//    fs_visualise();
    printf("- Written text to %u\n", e);

    e = fs_close(fd);
    if (e == -1) {
        return -1;
    }
    printf("- Closed file %u\n", e);

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

}