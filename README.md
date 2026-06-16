# SOA Project: Pintos (Virtual Memory)

This repository contains the implementation of the **Pintos** project, developed within the **Operating Systems and Architectures (SOA)** course. The project implements a functional educational operating system, focusing on virtual memory management, process handling, and a persistent file system.

## Team Members
* **FARCĂȘANU LARISA-MARIA**
* **MUREȘAN ADRIAN-GABRIEL**
* **TIRLA GABRIEL-MIHAI**

## Implemented Features
The implementation covers the following critical modules:

### 1. Threads
- Implementation of synchronization mechanisms (semaphores, locks, condition variables).
- Implementation of **priority donation** to prevent priority inversion in the scheduler.

### 2. User Programs
- Management of system calls (`syscalls`): `read`, `write`, `exec`, `wait`, `create`, `open`, `close`, `exit`.
- Memory protection through pointer verification (validating memory addresses passed from user to kernel).
- Loading and executing programs from files stored on the virtual disk.

### 3. Virtual Memory (VM)
- **Paging:** Management of the page table (`pagedir.c`).
- **Page Fault Handling:** Logic for *lazy loading* and dynamic stack growth.
- **Swap:** Management of the swap partition to allow running programs that exceed physical RAM capacity.
- **Frame Table:** Management of physical frames and implementation of a page eviction algorithm.

### 4. File System
- Implementation of an inode-based file system.
- **Buffer Cache:** Cache module to improve I/O performance on the disk.

## Compilation and Testing
The project was developed and tested on Linux-based environments (virtual machine).

**Steps for compilation and testing:**
1. Navigate to the build directory (within the `vm` subproject):
   `cd vm/build`
2. Compile the project:
   `make`
3. To run the tests, use the command:
   `make check`

---

# Proiect SOA: Pintos (Virtual Memory) - RO

Acest repository conține implementarea proiectului **Pintos**, realizată în cadrul cursului de **Sisteme de Operare și Arhitecturi (SOA)**. Proiectul implementează un sistem de operare educațional funcțional, cu accent pe gestionarea memoriei virtuale, a proceselor și a unui sistem de fișiere persistent.

## Membrii Echipei
* **FARCĂȘANU LARISA-MARIA**
* **MUREȘAN ADRIAN-GABRIEL**
* **TIRLA GABRIEL-MIHAI**

## Funcționalități Implementate
Implementarea acoperă următoarele module critice:

### 1. Threads
- Implementarea mecanismelor de sincronizare (semafoare, lock-uri, variabile condiționale).
- Implementarea **priority donation** pentru a preveni inversiunea de priorități în scheduler.

### 2. User Programs
- Gestionarea apelurilor de sistem (`syscalls`): `read`, `write`, `exec`, `wait`, `create`, `open`, `close`, `exit`.
- Protecția memoriei prin verificarea pointerilor (validarea adreselor de memorie transmise de la utilizator către kernel).
- Încărcarea și executarea programelor din fișierele stocate pe discul virtual.

### 3. Virtual Memory (VM)
- **Paging:** Gestionarea tabelului de pagini (`pagedir.c`).
- **Page Fault Handling:** Implementarea logică de *lazy loading* și creștere dinamică a stivei (`stack growth`).
- **Swap:** Gestionarea partiției de swap pentru a permite rularea programelor care depășesc dimensiunea RAM-ului fizic.
- **Frame Table:** Gestionarea cadrelor fizice și implementarea unui algoritm de înlocuire (eviction) a paginilor.

### 4. File System
- Implementarea unui sistem de fișiere bazat pe inode-uri.
- **Buffer Cache:** Modul de cache pentru a îmbunătăți performanța operațiilor I/O pe disc.

## Compilare și Testare
Proiectul a fost dezvoltat și testat pe medii bazate pe Linux (mașină virtuală).

**Pași pentru compilare și rulare:**
1. Navigați în directorul de build (din subproiectul `vm`):
   `cd vm/build`
2. Compilați proiectul:
   `make`
3. Pentru rularea testelor, utilizați comanda:
   `make check`
