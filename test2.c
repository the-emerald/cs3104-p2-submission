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
    char name[] = "ZZZ";
    int fd = fs_create(name);
    if (fd == -1) {
        return -1;
    }
    printf("- Created empty file 'qwerty' with FD %u\n", e);

    // Write
    char content[] = "this sentence makes your breathe manually";
    e = fs_write(fd, content, strlen(content) + 1);
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", e);

    fs_visualise();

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