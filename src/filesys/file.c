#include "filesys/file.h"
#include <debug.h>
#include "filesys/inode.h"
#include "threads/malloc.h"


struct file
  {
    struct inode *inode;        
    off_t pos;                  
    bool deny_write;            
  };


struct file *
file_open (struct inode *inode)
{
  struct file *file = calloc (1, sizeof *file);
  if (inode != NULL && file != NULL)
    {
      file->inode = inode;
      file->pos = 0;
      file->deny_write = false;
      return file;
    }
  else
    {
      inode_close (inode);
      free (file);
      return NULL;
    }
}


struct file *
file_reopen (struct file *file)
{
  return file_open (inode_reopen (file->inode));
}


void
file_close (struct file *file)
{
  if (file != NULL)
    {
      file_allow_write (file);
      inode_close (file->inode);
      free (file);
    }
}


struct inode *
file_get_inode (struct file *file)
{
  return file->inode;
}


off_t
file_read (struct file *file, void *buffer, off_t size)
{
  off_t bytes_read = inode_read_at (file->inode, buffer, size, file->pos);
  file->pos += bytes_read;
  return bytes_read;
}


off_t
file_read_at (struct file *file, void *buffer, off_t size, off_t file_ofs)
{
  return inode_read_at (file->inode, buffer, size, file_ofs);
}


off_t
file_write (struct file *file, const void *buffer, off_t size)
{
  off_t bytes_written = inode_write_at (file->inode, buffer, size, file->pos);
  file->pos += bytes_written;
  return bytes_written;
}


off_t
file_write_at (struct file *file, const void *buffer, off_t size,
               off_t file_ofs)
{
  return inode_write_at (file->inode, buffer, size, file_ofs);
}


void
file_deny_write (struct file *file)
{
  ASSERT (file != NULL);
  if (!file->deny_write)
    {
      file->deny_write = true;
      inode_deny_write (file->inode);
    }
}


void
file_allow_write (struct file *file)
{
  ASSERT (file != NULL);
  if (file->deny_write)
    {
      file->deny_write = false;
      inode_allow_write (file->inode);
    }
}


off_t
file_length (struct file *file)
{
  ASSERT (file != NULL);
  return inode_length (file->inode);
}


void
file_seek (struct file *file, off_t new_pos)
{
  ASSERT (file != NULL);
  ASSERT (new_pos >= 0);
  file->pos = new_pos;
}


off_t
file_tell (struct file *file)
{
  ASSERT (file != NULL);
  return file->pos;
}
