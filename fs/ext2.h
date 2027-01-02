#ifndef EXT2_H_
# define EXT2_H_

#include <stdint.h>

/*
 * Starts at offset 1024 (0x400)
 * Struct is 1024B
 * */
typedef struct {
    /* Base fields */
    uint32_t    inodeCount;
    uint32_t    blockCount;
    uint32_t    reservedBlockCount;
    uint32_t    unallocatedBlockCount;
    uint32_t    unallocatedInodesCount;
    uint32_t    startingBlockNumber;

    uint32_t    logBlockSize;
    uint32_t    logFragmentSize;

    uint32_t    blockGroupBlockCount;
    uint32_t    blockGroupFragmentCount;
    uint32_t    blockGroupInodeCount;

    uint32_t    lastMountTime;
    uint32_t    lastWrittenTime;
    uint16_t    mountsSinceConsistencyCheck;
    uint16_t    moutsRemainingBeforeConsistencyCheck;

    uint16_t    ext2Magic; /* 0xef53 */
    uint16_t    fsState;
    uint16_t    errorHandlingMethod;
    uint16_t    versionMinor;
    uint32_t    lastConsistencyCheck;
    uint32_t    consistencyCheckInterval;
    uint32_t    CreatorOSID;
    uint32_t    versionMajor;

    uint16_t    reservedUID;
    uint16_t    reservedGID;

    /* Extended fields (if major version >= 1) */
    uint32_t    firstNonReservedInode; // Always 11 before 1.0
    uint16_t    inodeSize; // Always 128 before 1.0
    uint16_t    blockGroupForThisSuperblock;
    uint32_t    optionalFeatures;
    uint32_t    requiredRWFeatures;
    uint32_t    requiredWRITEFeatures;
    char        fileSystemID[16];
    char        volumeName[16];
    char        lastMountedVolume[64];
    uint32_t    compressionAlgorithms;
    uint8_t     fileBlocksToPreallocate;
    uint8_t     dirBlocksToPreallocate;
    uint16_t    __padding;
    char        journalID[16];
    uint32_t    journalInode;
    uint32_t    journalDevice;
    uint32_t    orphanInodeListHead;

    // The following aren't from OSDev but are documented in
    // Linux's ext2.h header, which I trust more
    uint32_t    hashSeed[4]; /* HTREE hash seed */
    uint8_t     defaultHashVersion;
    uint8_t     _reserved_char_pad;
    uint16_t    _reserved_word_pad;
    uint32_t    defaultMountOps;
    uint32_t    firstMetaBg;
    uint32_t    __reserved_padding[190];
    /* -> Bytes from here to 1024 unused */
} Ext2Superblock;

typedef struct {
    uint32_t    blockUsageBitmapAddress;
    uint32_t    inodeUsageBitmapAddress;
    uint32_t    inodeTableStartingBlock;
    uint16_t    unallocatedBlocksInGroup;
    uint16_t    unallocatedInodesInGroup;
    uint16_t    directoriesInGroup;
    char        __reserved_padding[14];
} Ext2BlockGroupDescritor;

uint8_t readSuperblock();

#endif
