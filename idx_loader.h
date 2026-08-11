#pragma once
#include<stdio.h>
typedef struct 
{
    void *array;
    int count;
    int *dim_array;
    int data_type;
    int dim;
} file_info;

file_info* IDX_file_info(const char *str);
