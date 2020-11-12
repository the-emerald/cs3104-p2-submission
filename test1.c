//
// Created by emerald on 11/11/20.
//

#include <stdio.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 1: Make FS and Mount FS\n");
    e = make_fs("test1.f8");
    if (e == -1) {
        perror("could not make fs");
    }
    e = mount_fs("test1.f8");
    if (e == -1) {
        perror("could not mount fs");
    }
}