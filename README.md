# - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# Name : David Ola
# SID : 1811947
# CCID : doola
# - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

# Design Choices
I tried to reduce the amount of redundant code by creating helper functions that were defined inside of my header. In-addition, I also created external variables to allow for every function to access consistent data. Since there was no multi-threading involved, these external functions didn't require any fixes to potential race conditions

For the individual reading, writing, and the instruction pointer utilised the file functions in the standard C library. Usually, fseek() would first set the file offset to the cylinder group that I wanted to access. Then fread() automatically reads bytes and trnaslates them into a Cylinder Group object (by loading the bytes into the Cylinder Group).

I utilised left-shift right, left-shift left, bit manipulation, and many other methods learned in computer architecture to interact with the bitmap in the Cylinder Group. I relied on internet sources for many of the bitmap executions, i.e.:

1. https://en.cppreference.com/c/language/operator_arithmetic - Bitwise operations
2. https://graphics.stanford.edu/~seander/bithacks.html - More tips on using bytes
3. https://gcc.gnu.org/onlinedocs/gcc/Other-Builtins.html - Built-in functions like __builtin_popcountll that allowed me to count the number of 1's in an unsigned integer

# Syscalls Used in Functions
`fs_buff`:
N/A - Only accesses to memory

`fs_cd`:
[ fseek (lseek), fread (read), printf (stdout, write) ]

`fs_create`:
[ fseek (lseek), fread (read), fwrite (write), fflush (write), printf (stdout, write) ] 

`fs_defrag`:
[ fseek (lseek), fread (read), fwrite (write), fflush (write), printf (stdout, write) ]

`fs_delete`:
[ fseek (lseek), fread (read), fwrite (write), fflush (write), printf (stdout, write) ]

`fs_ls`:
[fseek (lseek), fread (read), printf (stdout, write) ]

`fs_mount`:
[fclose (close), fprintf(stdout, write)]

`fs_read`:
[fseek (lseek), fread (read)]

`fs_write`:
[fseek (lseek), fwrite (write), fflush (write), fprintf (write)]


#Testing
I tested my program using a docker container that had the image of a Linux machine. The image was updated when code was changed, and then specific test-cases were run after I entered into the container. The output of one of the test-cases was piped into an output/results.txt file, and then the `diff` keyword was used to find the difference between the expected and actual results.

After, the program was duplicated and moved to a lab machine using `ssh`, to verify that it compiled.





