



#include "threads/synch.h"
#include <stdio.h>
#include <string.h>
#include "threads/interrupt.h"
#include "threads/thread.h"

static bool comparator_greater_thread_priority(const struct list_elem*, const struct list_elem*, void *);
static bool comparator_greater_lock_priority(const struct list_elem*, const struct list_elem*, void *);
static bool comparator_greater_sema_priority(const struct list_elem*, const struct list_elem*, void *);


void
sema_init (struct semaphore *sema, unsigned value)
{
  ASSERT (sema != NULL);

  sema->value = value;
  list_init (&sema->waiters);
}


void
sema_down (struct semaphore *sema)
{
  enum intr_level old_level;

  ASSERT (sema != NULL);
  ASSERT (!intr_context ());

  old_level = intr_disable ();
  while (sema->value == 0)
    {
      list_insert_ordered (&sema->waiters, &thread_current()->elem,
          comparator_greater_thread_priority, NULL);
      thread_block ();
    }
  sema->value--;
  intr_set_level (old_level);
}


bool
sema_try_down (struct semaphore *sema)
{
  enum intr_level old_level;
  bool success;

  ASSERT (sema != NULL);

  old_level = intr_disable ();
  if (sema->value > 0)
    {
      sema->value--;
      success = true;
    }
  else
    success = false;
  intr_set_level (old_level);

  return success;
}


void
sema_up (struct semaphore *sema)
{
  enum intr_level old_level;
  struct thread *target = NULL;

  ASSERT (sema != NULL);

  old_level = intr_disable ();

  sema->value++;

  if (!list_empty (&sema->waiters)) {
    list_sort(&(sema->waiters), comparator_greater_thread_priority, NULL);

    
    target = list_entry (list_pop_front (&sema->waiters), struct thread, elem);
    thread_unblock (target);
  }

  intr_set_level (old_level);
}

static void sema_test_helper (void *sema_);


void
sema_self_test (void)
{
  struct semaphore sema[2];
  int i;

  printf ("Testing semaphores...");
  sema_init (&sema[0], 0);
  sema_init (&sema[1], 0);
  thread_create ("sema-test", PRI_DEFAULT, sema_test_helper, &sema);
  for (i = 0; i < 10; i++)
    {
      sema_up (&sema[0]);
      sema_down (&sema[1]);
    }
  printf ("done.\n");
}


static void
sema_test_helper (void *sema_)
{
  struct semaphore *sema = sema_;
  int i;

  for (i = 0; i < 10; i++)
    {
      sema_down (&sema[0]);
      sema_up (&sema[1]);
    }
}


void
lock_init (struct lock *lock)
{
  ASSERT (lock != NULL);

  lock->holder = NULL;
  lock->priority = PRI_MIN;
  sema_init (&lock->semaphore, 1);
}


void
lock_acquire (struct lock *lock)
{
  ASSERT (lock != NULL);
  ASSERT (!intr_context ());
  ASSERT (!lock_held_by_current_thread (lock));

  
  struct lock *current_lock = lock;
  struct thread *t_holder = lock->holder; 
  struct thread *t_current = thread_current();

  
  t_current->waiting_lock = lock;

  if(t_holder == NULL) {
    current_lock->priority = t_current->priority;
  }

  while (t_holder != NULL && t_holder->priority < t_current->priority) {
    
    thread_priority_donate(t_holder, t_current->priority);

    if (current_lock->priority < t_current->priority) {
      current_lock->priority = t_current->priority;
    }

      current_lock = t_holder->waiting_lock;
      if(current_lock == NULL) break;
      t_holder = current_lock->holder;
  }

  sema_down (&lock->semaphore);
  lock->holder = thread_current ();

  
  lock->holder->waiting_lock = NULL; 
  list_insert_ordered(&(lock->holder->locks), &(lock->lockelem),
      comparator_greater_lock_priority, NULL);
}


bool
lock_try_acquire (struct lock *lock)
{
  bool success;

  ASSERT (lock != NULL);
  ASSERT (!lock_held_by_current_thread (lock));

  success = sema_try_down (&lock->semaphore);
  if (success) {
    struct thread *t_current = thread_current();
    lock->holder = t_current;
  }
  return success;
}


void
lock_release (struct lock *lock)
{
  ASSERT (lock != NULL);
  ASSERT (lock_held_by_current_thread (lock));

  struct thread *t_current = thread_current();

  lock->holder = NULL;
  sema_up (&lock->semaphore);

  
  list_remove (&lock->lockelem);

  
  if (list_empty(&t_current->locks)) {
    
    
    thread_priority_donate(t_current, t_current->original_priority);
  }
  else {
    
    
    list_sort(&(t_current->locks), comparator_greater_lock_priority, NULL); 
    struct lock *highest_lock = list_entry( list_front(&(t_current->locks)), struct lock, lockelem );

    thread_priority_donate(t_current, highest_lock->priority);

  }

}


bool
lock_held_by_current_thread (const struct lock *lock)
{
  ASSERT (lock != NULL);

  return lock->holder == thread_current ();
}


struct semaphore_elem
  {
    struct list_elem elem;              
    struct semaphore semaphore;         
  };


void
cond_init (struct condition *cond)
{
  ASSERT (cond != NULL);

  list_init (&cond->waiters);
}


void
cond_wait (struct condition *cond, struct lock *lock)
{
  struct semaphore_elem waiter;

  ASSERT (cond != NULL);
  ASSERT (lock != NULL);
  ASSERT (!intr_context ());
  ASSERT (lock_held_by_current_thread (lock));

  sema_init (&waiter.semaphore, 0);

  
  waiter.semaphore.priority = thread_current()->priority;
  list_insert_ordered (&cond->waiters, &(waiter.elem), comparator_greater_sema_priority, NULL);

  lock_release (lock);
  sema_down (&waiter.semaphore);
  lock_acquire (lock);
}


void
cond_signal (struct condition *cond, struct lock *lock UNUSED)
{
  ASSERT (cond != NULL);
  ASSERT (lock != NULL);
  ASSERT (!intr_context ());
  ASSERT (lock_held_by_current_thread (lock));

  if (!list_empty (&cond->waiters)) {
    sema_up (&list_entry (list_pop_front (&cond->waiters),
                          struct semaphore_elem, elem)->semaphore);
  }
}


void
cond_broadcast (struct condition *cond, struct lock *lock)
{
  ASSERT (cond != NULL);
  ASSERT (lock != NULL);

  while (!list_empty (&cond->waiters))
    cond_signal (cond, lock);
}



static bool
comparator_greater_thread_priority(const struct list_elem* a, const struct list_elem *b, void* aux UNUSED)
{
  const struct thread* x = list_entry(a, struct thread, elem);
  const struct thread* y = list_entry(b, struct thread, elem);
  ASSERT(x != NULL && y != NULL);
  return x->priority > y->priority;
}

static bool
comparator_greater_lock_priority(const struct list_elem* a, const struct list_elem *b, void* aux UNUSED)
{
  const struct lock* x = list_entry(a, struct lock, lockelem);
  const struct lock* y = list_entry(b, struct lock, lockelem);
  ASSERT(x != NULL && y != NULL);
  return x->priority > y->priority;
}

static bool
comparator_greater_sema_priority(const struct list_elem* a, const struct list_elem *b, void* aux UNUSED)
{
  const struct semaphore_elem* x = list_entry(a, struct semaphore_elem, elem);
  const struct semaphore_elem* y = list_entry(b, struct semaphore_elem, elem);
  ASSERT(x != NULL && y != NULL);
  return x->semaphore.priority > y->semaphore.priority;
}
