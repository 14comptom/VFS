/*
*FILE:      *storage.c
*AUTHOR:    *Comptom
*NOTES:     *Checks whether storage exists and if not, create and write
            *metadata
            *Standard color codes are red for [ERROR]
            *green for [INFO] and yello for [WARNING]

*WARNINGS   *
*LICENCE    *Licensed under MIT License.
*/

/*
    * 2 binary files are creted, metad.vfs and disk.vfs as binary files
    * metad holds metadata for all files and disk.vfs holds the actual user data
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/cdefs.h>
#include <time.h>


#include "storage.h"
#include "errors.h"
#include "utils.h"
//#include "utils.h"


#define PATH_BUFFER_SIZE 256

static int disk_exists(const char* md_p, const char* db_p){
    FILE *metad = fopen(md_p, "rb");
    FILE *disk = fopen(db_p, "rb");
    if(metad == NULL || disk == NULL){
        set_error(DISK_NOT_FOUND, true);
        set_error(CREATING_DISK, true);
        return DISK_NOT_FOUND;
    }
    else {
        set_error(DISK_FOUND, true);
    }

    fclose(metad);
    fclose(disk);

    return 0;
}

/*
    files mut either be at home or desktop for or from where the program was
    ran at.
 */

static int get_os_path(char *md_p, char* db_p){
    #if defined(__linux__) || defined(__APPLE__)
        char* home = getenv("HOME");
        if(home == NULL){
            set_error(FAILED_TO_GET_DISK_PATH, true);
            if(
                snprintf(md_p, PATH_BUFFER_SIZE, "metad.vfs") > PATH_BUFFER_SIZE
                ||
                snprintf(db_p, PATH_BUFFER_SIZE, "disk.vfs") > PATH_BUFFER_SIZE
            ) {
                set_error(FAILED_TO_CREATE_DISK, true);
                return 1;

            }
            return 0;
        }

        if(
            snprintf(md_p, PATH_BUFFER_SIZE, "%s/metad.vfs", home) >
            PATH_BUFFER_SIZE ||
            snprintf(db_p, PATH_BUFFER_SIZE, "%s/disk.vfs", home) >
            PATH_BUFFER_SIZE
        ) {
            set_error(FAILED_TO_CREATE_DISK, true);
            return 1;
        }
        return 0;
    /*
        if disk path resolution fails at this point,
        the whole system is shut down to prevent writing to
        a non-existent file.
     */
    #elif defined(_WIN32)
        char* userprofile = getenv("USERPROFILE");
        if(userprofile == NULL){
            set_error(FAILED_TO_GET_DISK_PATH, true);
            if(
                snprintf(md_p, PATH_BUFFER_SIZE, "metad.vfs") > PATH_BUFFER_SIZE
                ||
                snprintf(db_p, PATH_BUFFER_SIZE, "disk.vfs") > PATH_BUFFER_SIZE
            ) {
                set_error(FAILED_TO_CREATE_DISK, true);
                return 1;

            }
            return 0;
        }

        if(
            snprintf(p, PATH_BUFFER_SIZE, "%s\\Desktop\\metad.vfs", userprofile)
            > PATH_BUFFER_SIZE ||
            snprintf(p, PATH_BUFFER_SIZE, "%s\\Desktop\\disk.vfs", userprofile)
            > PATH_BUFFER_SIZE
        ) {
            set_error(FAILED_TO_CREATE_DISK, true);
            return 1;
        }
        return 0;
    #else
        set_error(UNSUPPORTED_PLATFORM, true);
        return 1;
    #endif
}

void construct_db_superblock(void);
void construct_metad_superblock(void);
static int create_disk_file(const char* md_p, const char* db_p){
    FILE *metad = fopen(md_p, "ab");
    FILE *disk = fopen(db_p, "ab");
    if(disk == NULL || metad == NULL){
        set_error(FAILED_TO_CREATE_DISK, true);
        return 1;
    }

    FILE* fs_file_path_storage = fopen("vfs_file_paths_on_OS", "a");
    /* We return failed to create disk since if paths are not saved, subsequent
       'boots' of the fs will recreate the disk hence deleting all
      previos stored items in the fs. */
    if(fs_file_path_storage == NULL) return FAILED_TO_CREATE_DISK;

    fprintf(fs_file_path_storage, "%s\n", md_p);
    utils_sleep(500);
    fprintf(fs_file_path_storage, "%s\n",db_p);

    fclose(disk);
    fclose(metad);
    fclose(fs_file_path_storage);

    construct_db_superblock();
    construct_metad_superblock();
    return 0;
}

typedef struct {
    char metadata_file_path[PATH_BUFFER_SIZE];
    char db_file_path[PATH_BUFFER_SIZE];
} StoragePaths;

static StoragePaths storage_paths;
StoragePaths* storage_path = &storage_paths;


void strip_path_trailing_whitespace(char* path) {
    char* src = path;
    while(*src != '\0') {
        if(*src == '\n' || *src == '\r' || *src == '\t') {
            *src = '\0';
            break;
        }

        src +=1;
    }
}

int vfs_storage_init(void){
    #define NUMBER_OF_FS_FILES 2
    char metad_path[PATH_BUFFER_SIZE];
    char db_path[PATH_BUFFER_SIZE];

    /*
        The location of the file path is stored in vfs_file_paths_on_OS.
        Missing file assumes that the fs in non existent and begins creating a
        new file system
        This might fail if the vfs_file_paths_on_OS file is deleted or corrupted
        on os even if the fs is intact.
        This file lives on the same location as the fs program.
     */
    FILE *fs_file_path_storage = fopen("vfs_file_paths_on_OS", "r");
    if(fs_file_path_storage == NULL) {
       get_os_path(metad_path, db_path);
       snprintf(storage_path->metadata_file_path, sizeof(storage_path->metadata_file_path), "%s", metad_path);
               snprintf(storage_path->db_file_path, sizeof(storage_path->db_file_path), "%s", db_path);
       if(disk_exists(metad_path, db_path) == DISK_NOT_FOUND){
           create_disk_file(metad_path, db_path);
           // return value is ignored since failure results to system shut down.
       }
    } else {
        for(int i=0; i<NUMBER_OF_FS_FILES; i+=1) {
            if(i==0) {
                fgets(metad_path, PATH_BUFFER_SIZE, fs_file_path_storage);
                strip_path_trailing_whitespace(metad_path);
            }

            if(i==1) {
                fgets(db_path, PATH_BUFFER_SIZE, fs_file_path_storage);
                strip_path_trailing_whitespace(db_path);
            }
        }
        time_t now;
        time(&now);
        printf("%s\n", ctime(&now));
        printf("Taken the file_exists path: %s, %s\n", metad_path, db_path);
        printf("%zu\n", sizeof(Extent));

        fclose(fs_file_path_storage);
        snprintf(storage_path->metadata_file_path, sizeof(storage_path->metadata_file_path), "%s", metad_path);
        snprintf(storage_path->db_file_path, sizeof(storage_path->db_file_path), "%s", db_path);
    }




    strcpy(storage_path->db_file_path, db_path);
    strcpy(storage_path->metadata_file_path, metad_path);


    return 0;


}

time_t get_current_time(void) {
    time_t now;
    time(&now);

    return now;
}

void print_logged_time(time_t *time) {
    printf("%s", ctime(time));
}

#define VFS_UUID 0x0A1A0A0D53467689ULL
#define HIGHEST_ASSIGNED_ID  0
#define TOTAL_BLOCKS (BLOCK_SIZE)*8*TOTAL_NUMBER_OF_BITMAP_BLOCKS
#define FS_SIZE (BLOCK_SIZE) * (TOTAL_BLOCKS)
#define TOTAL_NUMBER_OF_BITMAP_BLOCKS 5

typedef struct {
    uint64_t vfs_uuid;
    uint32_t highest_assinged_id;
    uint32_t highest_assigned_id_backup;
    uint32_t total_blokcs;
    uint32_t fs_size;
    time_t fs_creation_timestamp;
    uint8_t superblock_index;
    uint8_t default_bitmap_indexes[TOTAL_NUMBER_OF_BITMAP_BLOCKS];
} DbSuperblock;

/*
    This is meant to save user defined settings.
 */
typedef struct {
    uint8_t metad_superblock[BLOCK_SIZE];
} MetadSuperblock;

static DbSuperblock db_superblock(void) {
    DbSuperblock superblock;

    /*
        This version, bitmaps are in 5 blocks from block 2 - 6 after the
        superblock.
    */
    uint8_t bitmap_indexes[TOTAL_NUMBER_OF_BITMAP_BLOCKS] =
                            {0x1, 0x2, 0x3, 0x4, 0x5};

    superblock.vfs_uuid = (uint64_t)VFS_UUID;
    superblock.total_blokcs = (uint32_t)TOTAL_BLOCKS;
    superblock.fs_creation_timestamp = get_current_time();
    superblock.fs_size = (uint32_t)FS_SIZE;
    superblock.highest_assinged_id = (uint32_t)HIGHEST_ASSIGNED_ID;
    superblock.highest_assigned_id_backup = (uint32_t)HIGHEST_ASSIGNED_ID;
    superblock.superblock_index = 0x0;
    memcpy(superblock.default_bitmap_indexes, bitmap_indexes,
            sizeof(bitmap_indexes));

    return superblock;
}

static MetadSuperblock metad_superblock(void) {
    MetadSuperblock superblock;

    memset(superblock.metad_superblock, 0, BLOCK_SIZE);

    return superblock;
}

_Static_assert(sizeof(DbSuperblock) <= BLOCK_SIZE,
                "DB superblock is larger than 512");
_Static_assert(sizeof(MetadSuperblock) <= BLOCK_SIZE,
                "Metadata superblock is larger than 512");



void construct_db_superblock(void) {
    if(storage_path == NULL) set_error(FAILED_TO_GET_DISK_PATH, true);
    FILE* disk = fopen(storage_path->db_file_path, "r+b");

    if(disk == NULL) set_error(FAILED_TO_OPEN_DISK, true);

    DbSuperblock superblock = db_superblock();
    uint8_t block_buffer[BLOCK_SIZE];
    fseek(disk, 0, SEEK_SET);
    memset(block_buffer, 0, BLOCK_SIZE);
    memcpy(block_buffer, &superblock, sizeof(DbSuperblock));
    fwrite(&block_buffer, sizeof(DbSuperblock), 1, disk);

    fclose(disk);
}

void construct_metad_superblock(void) {
    if(storage_path == NULL) set_error(FAILED_TO_GET_DISK_PATH, true);
    FILE* metad = fopen(storage_path->metadata_file_path, "r+b");

    if(metad == NULL) set_error(FAILED_TO_OPEN_DISK, true);

    MetadSuperblock superblock = metad_superblock();

    fseek(metad, 0, SEEK_SET);
    fwrite(&superblock, sizeof(MetadSuperblock), 1, metad);
    fclose(metad);
}

/*
    *Static allocator - Arena all.
    *before any second and baove write for any file, data per block is
    *compared here with existing data on disk to determine which blocks
    *need changing.
 */
/* 32KB stack arena size for each instance of the arena_size */
#define ARENA_BLOCK_SIZE (4*1024)
#define ARENA_TOTAL_BLOCKS 8
#define ARENA_SIZE (ARENA_TOTAL_BLOCKS*ARENA_BLOCK_SIZE)


typedef struct {
    char arena[ARENA_SIZE];
    char arena_backup[ARENA_SIZE];

    size_t* size_written;
    bool arena_dirty;
    bool arena_locked;
} ArenaAllocator;

static ArenaAllocator arena_pool;
ArenaAllocator *arena = &arena_pool;

/*
    This is called in any write that is not the inital write. It is supposed
    check whether any block of the original data has changed and instead of
    rewriting all blocks
 */
void* arena_alloc(uint8_t* data, size_t size_req) {
    if(
       ( data == NULL &&
        arena == NULL &&
        arena->arena_dirty == true) ||
       size_req >= (ARENA_SIZE * 2) ||
       size_req <= 0
    ) return NULL;

    return NULL;
}
