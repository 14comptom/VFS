/*
*FILE:      *storage.h
*AUTHOR:    *Comptom
*NOTES:     *Checks whether storage exists and if not, create and write
            *metadata

*WARNINGS   *
*LICENCE    *Licensed under MIT License.
*/

#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#define PATH_BUFFER_SIZE 256
#define MAX_NAME_SIZE 256
int vfs_storage_init(void);

/* If a block is not full, and more pace than one byte is remaining, this wil
   be attached to the end of the block to enable checking of endinf of block.
  stack allocator reads all bytes and inteprets or compares before to this value */

#define BLOCK_END ((uint8_t)-0x1)
#define BLOCK_SIZE 512

/*
    Used when a file fragments are more than (BLOCK_SIZE - vfs_file_inode) /
    sizeof(Extent). A new block is used to and new fragment tracking are kept
    here.
    Instances of Extent show from where to read and write from/to.
 */
typedef struct {
    uint16_t start;
    uint16_t end;
} Extent;

typedef struct {
    uint8_t file_modes;
    /* 1 for superuser, 0 for normal user */
    uint8_t file_owner;
    size_t file_size;
    time_t file_created_at;
    time_t file_last_modified;
    uint16_t first_block;
    uint8_t file_generation;
    bool is_dir;
    /* shows pointer to which file it is copied from if true. */
    uint8_t copy_tag;
    /* Ensures any modification of file with another file having
       copied it makes a full rewrite of it to prevent corruption in the
      case the other files need the original version of this
      */
    bool is_copied;
    /* Id are given incrementally regardless of file of directory. */
    uint16_t file_id;
    /* Tracks parent file/folder creating this for ease in file path tracking */
    uint16_t parent_id;
    /*
        Mark block an subsequent blocks free Witten on blocks after index blocks
    */
    uint8_t freed;
    const char file_name[MAX_NAME_SIZE];

} vfs_file_inode;

#define INODE_BLOCK_FREE_SPACE ((BLOCK_SIZE) - sizeof((vfs_file_inode)))
/* The remaining space is used to give a pointer to the next fragment tracking */
#define POSSIBLE_BLOCK_TRACKED_AFTER_INODE ((INODE_BLOCK_FREE_SPACE)/sizeof((Extent)) -1

#endif
