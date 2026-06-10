#include "filesys/inode.h"
#include <list.h>
#include <debug.h>
#include <round.h>
#include <string.h>
#include "filesys/filesys.h"
#include "filesys/free-map.h"
#include "filesys/cache.h"
#include "threads/malloc.h"


#define INODE_MAGIC 0x494e4f44

#define DIRECT_BLOCKS_COUNT 123
#define INDIRECT_BLOCKS_PER_SECTOR 128


struct inode_disk
  {
    
    block_sector_t direct_blocks[DIRECT_BLOCKS_COUNT];
    block_sector_t indirect_block;
    block_sector_t doubly_indirect_block;

    bool is_dir;
    off_t length;                       
    unsigned magic;                     
  };

struct inode_indirect_block_sector {
  block_sector_t blocks[INDIRECT_BLOCKS_PER_SECTOR];
};

static bool inode_allocate (struct inode_disk *disk_inode);
static bool inode_reserve (struct inode_disk *disk_inode, off_t length);
static bool inode_deallocate (struct inode *inode);


static inline size_t
bytes_to_sectors (off_t size)
{
  return DIV_ROUND_UP (size, BLOCK_SECTOR_SIZE);
}

static inline size_t
min (size_t a, size_t b)
{
  return a < b ? a : b;
}


struct inode
  {
    struct list_elem elem;              
    block_sector_t sector;              
    int open_cnt;                       
    bool removed;                       
    int deny_write_cnt;                 
    struct inode_disk data;             
  };

static block_sector_t
index_to_sector (const struct inode_disk *idisk, off_t index)
{
  off_t index_base = 0, index_limit = 0;   
  block_sector_t ret;

  
  index_limit += DIRECT_BLOCKS_COUNT * 1;
  if (index < index_limit) {
    return idisk->direct_blocks[index];
  }
  index_base = index_limit;

  
  index_limit += 1 * INDIRECT_BLOCKS_PER_SECTOR;
  if (index < index_limit) {
    struct inode_indirect_block_sector *indirect_idisk;
    indirect_idisk = calloc(1, sizeof(struct inode_indirect_block_sector));
    buffer_cache_read (idisk->indirect_block, indirect_idisk);

    ret = indirect_idisk->blocks[ index - index_base ];
    free(indirect_idisk);

    return ret;
  }
  index_base = index_limit;

  
  index_limit += 1 * INDIRECT_BLOCKS_PER_SECTOR * INDIRECT_BLOCKS_PER_SECTOR;
  if (index < index_limit) {
    
    off_t index_first =  (index - index_base) / INDIRECT_BLOCKS_PER_SECTOR;
    off_t index_second = (index - index_base) % INDIRECT_BLOCKS_PER_SECTOR;

    
    struct inode_indirect_block_sector *indirect_idisk;
    indirect_idisk = calloc(1, sizeof(struct inode_indirect_block_sector));

    buffer_cache_read (idisk->doubly_indirect_block, indirect_idisk);
    buffer_cache_read (indirect_idisk->blocks[index_first], indirect_idisk);
    ret = indirect_idisk->blocks[index_second];

    free(indirect_idisk);
    return ret;
  }

  
  return -1;
}


static block_sector_t
byte_to_sector (const struct inode *inode, off_t pos)
{
  ASSERT (inode != NULL);
  if (0 <= pos && pos < inode->data.length) {
    
    off_t index = pos / BLOCK_SECTOR_SIZE;
    return index_to_sector (&inode->data, index);
  }
  else
    return -1;
}


static struct list open_inodes;


void
inode_init (void)
{
  list_init (&open_inodes);
}


bool
inode_create (block_sector_t sector, off_t length, bool is_dir)
{
  struct inode_disk *disk_inode = NULL;
  bool success = false;

  ASSERT (length >= 0);

  
  ASSERT (sizeof *disk_inode == BLOCK_SECTOR_SIZE);

  disk_inode = calloc (1, sizeof *disk_inode);
  if (disk_inode != NULL)
    {
      disk_inode->length = length;
      disk_inode->magic = INODE_MAGIC;
      disk_inode->is_dir = is_dir;
      if (inode_allocate (disk_inode))
        {
          buffer_cache_write (sector, disk_inode);
          success = true;
        }
      free (disk_inode);
    }
  return success;
}


struct inode *
inode_open (block_sector_t sector)
{
  struct list_elem *e;
  struct inode *inode;

  
  for (e = list_begin (&open_inodes); e != list_end (&open_inodes);
       e = list_next (e))
    {
      inode = list_entry (e, struct inode, elem);
      if (inode->sector == sector)
        {
          inode_reopen (inode);
          return inode;
        }
    }

  
  inode = malloc (sizeof *inode);
  if (inode == NULL)
    return NULL;

  
  list_push_front (&open_inodes, &inode->elem);
  inode->sector = sector;
  inode->open_cnt = 1;
  inode->deny_write_cnt = 0;
  inode->removed = false;

  buffer_cache_read (inode->sector, &inode->data);
  return inode;
}


struct inode *
inode_reopen (struct inode *inode)
{
  if (inode != NULL)
    inode->open_cnt++;
  return inode;
}


block_sector_t
inode_get_inumber (const struct inode *inode)
{
  return inode->sector;
}


void
inode_close (struct inode *inode)
{
  
  if (inode == NULL)
    return;

  
  if (--inode->open_cnt == 0)
    {
      
      list_remove (&inode->elem);

      
      if (inode->removed)
        {
          free_map_release (inode->sector, 1);
          inode_deallocate (inode);
        }

      free (inode);
    }
}


void
inode_remove (struct inode *inode)
{
  ASSERT (inode != NULL);
  inode->removed = true;
}


off_t
inode_read_at (struct inode *inode, void *buffer_, off_t size, off_t offset)
{
  uint8_t *buffer = buffer_;
  off_t bytes_read = 0;
  uint8_t *bounce = NULL;

  while (size > 0)
    {
      
      block_sector_t sector_idx = byte_to_sector (inode, offset);
      int sector_ofs = offset % BLOCK_SECTOR_SIZE;

      
      off_t inode_left = inode_length (inode) - offset;
      int sector_left = BLOCK_SECTOR_SIZE - sector_ofs;
      int min_left = inode_left < sector_left ? inode_left : sector_left;

      
      int chunk_size = size < min_left ? size : min_left;
      if (chunk_size <= 0)
        break;

      if (sector_ofs == 0 && chunk_size == BLOCK_SECTOR_SIZE)
        {
          
          buffer_cache_read (sector_idx, buffer + bytes_read);
        }
      else
        {
          
          if (bounce == NULL)
            {
              bounce = malloc (BLOCK_SECTOR_SIZE);
              if (bounce == NULL)
                break;
            }
          buffer_cache_read (sector_idx, bounce);
          memcpy (buffer + bytes_read, bounce + sector_ofs, chunk_size);
        }

      
      size -= chunk_size;
      offset += chunk_size;
      bytes_read += chunk_size;
    }
  free (bounce);

  return bytes_read;
}


off_t
inode_write_at (struct inode *inode, const void *buffer_, off_t size,
                off_t offset)
{
  const uint8_t *buffer = buffer_;
  off_t bytes_written = 0;
  uint8_t *bounce = NULL;

  if (inode->deny_write_cnt)
    return 0;

  
  if( byte_to_sector(inode, offset + size - 1) == -1u ) {
    
    bool success;
    success = inode_reserve (& inode->data, offset + size);
    if (!success) return 0;  

    
    inode->data.length = offset + size;
    buffer_cache_write (inode->sector, & inode->data);
  }

  while (size > 0)
    {
      
      block_sector_t sector_idx = byte_to_sector (inode, offset);
      int sector_ofs = offset % BLOCK_SECTOR_SIZE;

      
      off_t inode_left = inode_length (inode) - offset;
      int sector_left = BLOCK_SECTOR_SIZE - sector_ofs;
      int min_left = inode_left < sector_left ? inode_left : sector_left;

      
      int chunk_size = size < min_left ? size : min_left;
      if (chunk_size <= 0)
        break;

      if (sector_ofs == 0 && chunk_size == BLOCK_SECTOR_SIZE)
        {
          
          buffer_cache_write (sector_idx, buffer + bytes_written);
        }
      else
        {
          
          if (bounce == NULL)
            {
              bounce = malloc (BLOCK_SECTOR_SIZE);
              if (bounce == NULL)
                break;
            }

          
          if (sector_ofs > 0 || chunk_size < sector_left)
            buffer_cache_read (sector_idx, bounce);
          else
            memset (bounce, 0, BLOCK_SECTOR_SIZE);
          memcpy (bounce + sector_ofs, buffer + bytes_written, chunk_size);
          buffer_cache_write (sector_idx, bounce);
        }

      
      size -= chunk_size;
      offset += chunk_size;
      bytes_written += chunk_size;
    }
  free (bounce);

  return bytes_written;
}


void
inode_deny_write (struct inode *inode)
{
  inode->deny_write_cnt++;
  ASSERT (inode->deny_write_cnt <= inode->open_cnt);
}


void
inode_allow_write (struct inode *inode)
{
  ASSERT (inode->deny_write_cnt > 0);
  ASSERT (inode->deny_write_cnt <= inode->open_cnt);
  inode->deny_write_cnt--;
}


off_t
inode_length (const struct inode *inode)
{
  return inode->data.length;
}


bool
inode_is_directory (const struct inode *inode)
{
  return inode->data.is_dir;
}


bool
inode_is_removed (const struct inode *inode)
{
  return inode->removed;
}

static
bool inode_allocate (struct inode_disk *disk_inode)
{
  return inode_reserve (disk_inode, disk_inode->length);
}

static bool
inode_reserve_indirect (block_sector_t* p_entry, size_t num_sectors, int level)
{
  static char zeros[BLOCK_SECTOR_SIZE];

  
  ASSERT (level <= 2);

  if (level == 0) {
    
    if (*p_entry == 0) {
      if(! free_map_allocate (1, p_entry))
        return false;
      buffer_cache_write (*p_entry, zeros);
    }
    return true;
  }

  struct inode_indirect_block_sector indirect_block;
  if(*p_entry == 0) {
    
    free_map_allocate (1, p_entry);
    buffer_cache_write (*p_entry, zeros);
  }
  buffer_cache_read(*p_entry, &indirect_block);

  size_t unit = (level == 1 ? 1 : INDIRECT_BLOCKS_PER_SECTOR);
  size_t i, l = DIV_ROUND_UP (num_sectors, unit);

  for (i = 0; i < l; ++ i) {
    size_t subsize = min(num_sectors, unit);
    if(! inode_reserve_indirect (& indirect_block.blocks[i], subsize, level - 1))
      return false;
    num_sectors -= subsize;
  }

  ASSERT (num_sectors == 0);
  buffer_cache_write (*p_entry, &indirect_block);
  return true;
}


static bool
inode_reserve (struct inode_disk *disk_inode, off_t length)
{
  static char zeros[BLOCK_SECTOR_SIZE];
  if (length < 0) return false;

  
  size_t num_sectors = bytes_to_sectors(length);
  size_t i, l;

  
  l = min(num_sectors, DIRECT_BLOCKS_COUNT * 1);
  for (i = 0; i < l; ++ i) {
    if (disk_inode->direct_blocks[i] == 0) { 
      if(! free_map_allocate (1, &disk_inode->direct_blocks[i]))
        return false;
      buffer_cache_write (disk_inode->direct_blocks[i], zeros);
    }
  }
  num_sectors -= l;
  if(num_sectors == 0) return true;

  
  l = min(num_sectors, 1 * INDIRECT_BLOCKS_PER_SECTOR);
  if(! inode_reserve_indirect (& disk_inode->indirect_block, l, 1))
    return false;
  num_sectors -= l;
  if(num_sectors == 0) return true;

  
  l = min(num_sectors, 1 * INDIRECT_BLOCKS_PER_SECTOR * INDIRECT_BLOCKS_PER_SECTOR);
  if(! inode_reserve_indirect (& disk_inode->doubly_indirect_block, l, 2))
    return false;
  num_sectors -= l;
  if(num_sectors == 0) return true;

  ASSERT (num_sectors == 0);
  return false;
}

static void
inode_deallocate_indirect (block_sector_t entry, size_t num_sectors, int level)
{
  
  ASSERT (level <= 2);

  if (level == 0) {
    free_map_release (entry, 1);
    return;
  }

  struct inode_indirect_block_sector indirect_block;
  buffer_cache_read(entry, &indirect_block);

  size_t unit = (level == 1 ? 1 : INDIRECT_BLOCKS_PER_SECTOR);
  size_t i, l = DIV_ROUND_UP (num_sectors, unit);

  for (i = 0; i < l; ++ i) {
    size_t subsize = min(num_sectors, unit);
    inode_deallocate_indirect (indirect_block.blocks[i], subsize, level - 1);
    num_sectors -= subsize;
  }

  ASSERT (num_sectors == 0);
  free_map_release (entry, 1);
}

static
bool inode_deallocate (struct inode *inode)
{
  off_t file_length = inode->data.length; 
  if(file_length < 0) return false;

  
  size_t num_sectors = bytes_to_sectors(file_length);
  size_t i, l;

  
  l = min(num_sectors, DIRECT_BLOCKS_COUNT * 1);
  for (i = 0; i < l; ++ i) {
    free_map_release (inode->data.direct_blocks[i], 1);
  }
  num_sectors -= l;

  
  l = min(num_sectors, 1 * INDIRECT_BLOCKS_PER_SECTOR);
  if(l > 0) {
    inode_deallocate_indirect (inode->data.indirect_block, l, 1);
    num_sectors -= l;
  }

  
  l = min(num_sectors, 1 * INDIRECT_BLOCKS_PER_SECTOR * INDIRECT_BLOCKS_PER_SECTOR);
  if(l > 0) {
    inode_deallocate_indirect (inode->data.doubly_indirect_block, l, 2);
    num_sectors -= l;
  }

  ASSERT (num_sectors == 0);
  return true;
}

