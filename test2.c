//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 2: Make, Mount, Write, Read FS\n");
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

    char* name = "qwerty";
    e = fs_create(name);
    if (e == -1) {
        return -1;
    }
    printf("- Created empty file 'qwerty'\n");

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

}