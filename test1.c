//
// Created by emerald on 11/11/20.
//

#include <stdio.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 1: Make, Mount, Unmount FS\n");
    e = make_fs("test1.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test1.f8\n");

    e = mount_fs("test1.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS at test1.f8\n");

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS at test1.f8\n");

}