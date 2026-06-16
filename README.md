# Proiect SOA: Pintos (Virtual Memory)

Acest repository conține implementarea proiectului **Pintos**, realizată în cadrul cursului de **Sisteme de Operare și Arhitecturi (SOA)**. Proiectul implementează un sistem de operare educațional funcțional, cu accent pe gestionarea memoriei virtuale, a proceselor și a unui sistem de fișiere persistent.

##  Membrii Echipei
* **FARCASANU LARISA-MARIA**
* **MURESAN ADRIAN-GABRIEL**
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

**Pași pentru compilare:**
1. Navigați în directorul de build (din subproiectul `vm`):
   ```bash
   cd vm/build
