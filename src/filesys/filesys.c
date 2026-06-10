#include "threads/thread.h"
#include "filesys/filesys.h"
#include "filesys/cache.h"
#include <debug.h>
#include <stdio.h>
#include <string.h>
#include "filesys/file.h"
#include "filesys/free-map.h"
#include "filesys/inode.h"
#include "filesys/directory.h"


struct block *fs_device;

static void do_format (void);


void
filesys_init (bool format)
{
  fs_device = block_get_role (BLOCK_FILESYS);
  if (fs_device == NULL)
    PANIC ("No file system device found, can't initialize file system.");

  inode_init ();
  free_map_init ();

  buffer_cache_init ();

  if (format)
    do_format ();

  free_map_open ();
}


void
filesys_done (void)
{
  free_map_close ();

  buffer_cache_close ();
}


bool
filesys_create (const char *path, off_t initial_size, bool is_dir)
{
  block_sector_t inode_sector = 0;

  
  char directory[ strlen(path) ];
  char file_name[ strlen(path) ];
  split_path_filename(path, directory, file_name);
  struct dir *dir = dir_open_path (directory);

  bool success = (dir != NULL
                  && free_map_allocate (1, &inode_sector)
                  && inode_create (inode_sector, initial_size, is_dir)
                  && dir_add (dir, file_name, inode_sector, is_dir));

  if (!success && inode_sector != 0)
    free_map_release (inode_sector, 1);
  dir_close (dir);

  return success;
}


struct file *
filesys_open (const char *name)
{
  int l = strlen(name);
  if (l == 0) return NULL;

  char directory[ l + 1 ];
  char file_name[ l + 1 ];
  split_path_filename(name, directory, file_name);
  struct dir *dir = dir_open_path (directory);
  struct inode *inode = NULL;

  
  if (dir == NULL) return NULL;

  if (strlen(file_name) > 0) {
    dir_lookup (dir, file_name, &inode);
    dir_close (dir);
  }
  else { 
    inode = dir_get_inode (dir);
  }

  
  if (inode == NULL || inode_is_removed (inode))
    return NULL;

  return file_open (inode);
}


bool
filesys_remove (const char *name)
{
  char directory[ strlen(name) ];
  char file_name[ strlen(name) ];
  split_path_filename(name, directory, file_name);
  struct dir *dir = dir_open_path (directory);

  bool success = (dir != NULL && dir_remove (dir, file_name));
  dir_close (dir);

  return success;
}


bool
filesys_chdir (const char *name)
{
  struct dir *dir = dir_open_path (name);

  if(dir == NULL) {
    return false;
  }

  
  dir_close (thread_current()->cwd);
  thread_current()->cwd = dir;
  return true;
}


static void
do_format (void)
{
  printf ("Formatting file system...");
  free_map_create ();
  if (!dir_create (ROOT_DIR_SECTOR, 16))
    PANIC ("root directory creation failed");
  free_map_close ();
  printf ("done.\n");
}
