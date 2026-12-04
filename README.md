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

# Functions

`fs_buff`:

`fs_cd`:

`fs_create`:

`fs_defrag`:

`fs_delete`:

`fs_ls`:

`fs_mount`:

`fs_read`:

`fs_write`:

explains your design choices, lists the system calls you used to implement each function, and elaborates on
how you tested your implementation. Make sure to cite all sources that you used in this file. You may use a
markup language, such as Markdown, to format this plain text file.
