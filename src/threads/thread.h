#ifndef THREADS_THREAD_H
#define THREADS_THREAD_H

#include <debug.h>
#include <list.h>
#include <stdint.h>

#ifdef VM
#include "vm/page.h"
#endif


enum thread_status
  {
    THREAD_RUNNING,     
    THREAD_READY,       
    THREAD_BLOCKED,     
    THREAD_DYING        
  };


typedef int tid_t;
#define TID_ERROR ((tid_t) -1)          


#define PRI_MIN 0                       
#define PRI_DEFAULT 31                  
#define PRI_MAX 63                      



struct thread
  {
    
    tid_t tid;                          
    enum thread_status status;          
    char name[16];                      
    uint8_t *stack;                     
    int priority;                       
    int original_priority;              
    struct list_elem allelem;           
    struct list_elem waitelem;          
    int64_t sleep_endtick;              

    
    struct list_elem elem;              

    
    struct lock *waiting_lock;          
    struct list locks;                  

#ifdef USERPROG
    
    uint32_t *pagedir;                  

    
    

    struct process_control_block *pcb;  
    struct list child_list;             

    struct list file_descriptors;       

    struct file *executing_file;        

    uint8_t *current_esp;               
#endif

#ifdef VM
    
    struct supplemental_page_table *supt;   

    
    struct list mmap_list;              
#endif

    
    struct dir *cwd;

    
    unsigned magic;                     
  };


extern bool thread_mlfqs;

void thread_init (void);
void thread_start (void);

void thread_tick (int64_t tick);
void thread_print_stats (void);

typedef void thread_func (void *aux);
tid_t thread_create (const char *name, int priority, thread_func *, void *);

void thread_block (void);
void thread_unblock (struct thread *);

void thread_sleep_until (int64_t wake_tick);

struct thread *thread_current (void);
tid_t thread_tid (void);
const char *thread_name (void);

void thread_exit (void) NO_RETURN;
void thread_yield (void);


typedef void thread_action_func (struct thread *t, void *aux);
void thread_foreach (thread_action_func *, void *);

int thread_get_priority (void);
void thread_set_priority (int);
void thread_priority_donate(struct thread *, int priority);

int thread_get_nice (void);
void thread_set_nice (int);
int thread_get_recent_cpu (void);
int thread_get_load_avg (void);

#endif 
