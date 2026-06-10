#include "threads/thread.h"
#include "filesys/directory.h"
#include <stdio.h>
#include <string.h>
#include <list.h>
#include "filesys/filesys.h"
#include "filesys/inode.h"
#include "threads/malloc.h"


struct dir
  {
    struct inode *inode;                
    off_t pos;                          
  };


struct dir_entry
  {
    block_sector_t inode_sector;        
    char name[NAME_MAX + 1];            
    bool in_use;                        
  };



void
split_path_filename(const char *path,
    char *directory, char *filename)
{
  int l = strlen(path);
  char *s = (char*) malloc( sizeof(char) * (l + 1) );
  memcpy (s, path, sizeof(char) * (l + 1));

  
  char *dir = directory;
  if(l > 0 && path[0] == '/') {
    if(dir) *dir++ = '/';
  }

  
  char *token, *p, *last_token = "";
  for (token = strtok_r(s, "/", &p); token != NULL;
       token = strtok_r(NULL, "/", &p))
  {
    
    int tl = strlen (last_token);
    if (dir && tl > 0) {
      memcpy (dir, last_token, sizeof(char) * tl);
      dir[tl] = '/';
      dir += tl + 1;
    }

    last_token = token;
  }

  if(dir) *dir = '\0';
  memcpy (filename, last_token, sizeof(char) * (strlen(last_token) + 1));
  free (s);

}



bool
dir_create (block_sector_t sector, size_t entry_cnt)
{
  bool success = true;
  success = inode_create (sector, entry_cnt * sizeof (struct dir_entry),  true);
  if(!success) return false;

  
  
  struct dir *dir = dir_open( inode_open(sector) );
  ASSERT (dir != NULL);
  struct dir_entry e;
  e.inode_sector = sector;
  if (inode_write_at(dir->inode, &e, sizeof e, 0) != sizeof e) {
    success = false;
  }
  dir_close (dir);

  return success;
}


struct dir *
dir_open (struct inode *inode)
{
  struct dir *dir = calloc (1, sizeof *dir);
  if (inode != NULL && dir != NULL)
    {
      dir->inode = inode;
      dir->pos = sizeof (struct dir_entry); 
      return dir;
    }
  else
    {
      inode_close (inode);
      free (dir);
      return NULL;
    }
}


struct dir *
dir_open_root (void)
{
  return dir_open (inode_open (ROOT_DIR_SECTOR));
}


struct dir *
dir_open_path (const char *path)
{
  
  int l = strlen(path);
  char s[l + 1];
  strlcpy(s, path, l + 1);

  
  struct dir *curr;
  if(path[0] == '/') { 
    curr = dir_open_root();
  }
  else { 
    struct thread *t = thread_current();
    if (t->cwd == NULL) 
      curr = dir_open_root();
    else {
      curr = dir_reopen( t->cwd );
    }
  }

  
  char *token, *p;
  for (token = strtok_r(s, "/", &p); token != NULL;
       token = strtok_r(NULL, "/", &p))
  {
    struct inode *inode = NULL;
    if(! dir_lookup(curr, token, &inode)) {
      dir_close(curr);
      return NULL; 
    }

    struct dir *next = dir_open(inode);
    if(next == NULL) {
      dir_close(curr);
      return NULL;
    }
    dir_close(curr);
    curr = next;
  }

  
  if (inode_is_removed (dir_get_inode(curr))) {
    dir_close(curr);
    return NULL;
  }

  return curr;
}


struct dir *
dir_reopen (struct dir *dir)
{
  return dir_open (inode_reopen (dir->inode));
}


void
dir_close (struct dir *dir)
{
  if (dir != NULL)
    {
      inode_close (dir->inode);
      free (dir);
    }
}


struct inode *
dir_get_inode (struct dir *dir)
{
  ASSERT (dir != NULL);
  return dir->inode;
}


static bool
lookup (const struct dir *dir, const char *name,
        struct dir_entry *ep, off_t *ofsp)
{
  struct dir_entry e;
  size_t ofs;

  ASSERT (dir != NULL);
  ASSERT (name != NULL);

  for (ofs = sizeof e; 
       inode_read_at (dir->inode, &e, sizeof e, ofs) == sizeof e;
       ofs += sizeof e)
    if (e.in_use && !strcmp (name, e.name))
      {
        if (ep != NULL)
          *ep = e;
        if (ofsp != NULL)
          *ofsp = ofs;
        return true;
      }
  return false;
}


bool
dir_is_empty (const struct dir *dir)
{
  struct dir_entry e;
  off_t ofs;

  for (ofs = sizeof e; 
       inode_read_at (dir->inode, &e, sizeof e, ofs) == sizeof e;
       ofs += sizeof e)
  {
    if (e.in_use)
      return false;
  }
  return true;
}


bool
dir_lookup (const struct dir *dir, const char *name,
            struct inode **inode)
{
  struct dir_entry e;

  ASSERT (dir != NULL);
  ASSERT (name != NULL);

  if (strcmp (name, ".") == 0) {
    
    *inode = inode_reopen (dir->inode);
  }
  else if (strcmp (name, "..") == 0) {
    
    inode_read_at (dir->inode, &e, sizeof e, 0);
    *inode = inode_open (e.inode_sector);
  }
  else if (lookup (dir, name, &e, NULL)) {
    
    *inode = inode_open (e.inode_sector);
  }
  else
    *inode = NULL;

  return *inode != NULL;
}


bool
dir_add (struct dir *dir, const char *name, block_sector_t inode_sector, bool is_dir)
{
  struct dir_entry e;
  off_t ofs;
  bool success = false;

  ASSERT (dir != NULL);
  ASSERT (name != NULL);

  
  if (*name == '\0' || strlen (name) > NAME_MAX)
    return false;

  
  if (lookup (dir, name, NULL, NULL))
    goto done;

  
  if (is_dir)
  {
    
    struct dir *child_dir = dir_open( inode_open(inode_sector) );
    if(child_dir == NULL) goto done;
    e.inode_sector = inode_get_inumber( dir_get_inode(dir) );
    if (inode_write_at(child_dir->inode, &e, sizeof e, 0) != sizeof e) {
      dir_close (child_dir);
      goto done;
    }
    dir_close (child_dir);
  }

  
  for (ofs = 0; inode_read_at (dir->inode, &e, sizeof e, ofs) == sizeof e;
       ofs += sizeof e)
    if (!e.in_use)
      break;

  
  e.in_use = true;
  strlcpy (e.name, name, sizeof e.name);
  e.inode_sector = inode_sector;
  success = inode_write_at (dir->inode, &e, sizeof e, ofs) == sizeof e;

 done:
  return success;
}


bool
dir_remove (struct dir *dir, const char *name)
{
  struct dir_entry e;
  struct inode *inode = NULL;
  bool success = false;
  off_t ofs;

  ASSERT (dir != NULL);
  ASSERT (name != NULL);

  
  if (!lookup (dir, name, &e, &ofs))
    goto done;

  
  inode = inode_open (e.inode_sector);
  if (inode == NULL)
    goto done;

  
  if (inode_is_directory (inode)) {
    
    struct dir *target = dir_open (inode);
    bool is_empty = dir_is_empty (target);
    dir_close (target);
    if (! is_empty) goto done; 
  }

  
  e.in_use = false;
  if (inode_write_at (dir->inode, &e, sizeof e, ofs) != sizeof e)
    goto done;

  
  inode_remove (inode);
  success = true;

 done:
  inode_close (inode);
  return success;
}


bool
dir_readdir (struct dir *dir, char name[NAME_MAX + 1])
{
  struct dir_entry e;

  while (inode_read_at (dir->inode, &e, sizeof e, dir->pos) == sizeof e)
    {
      dir->pos += sizeof e;
      if (e.in_use)
        {
          strlcpy (name, e.name, NAME_MAX + 1);
          return true;
        }
    }
  return false;
}
