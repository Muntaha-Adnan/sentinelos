#include <iostream>     // cout for output
#include <cstring>      // strcpy, strlen for text handling
#include <unistd.h>     // fork, pipe, read, write, close
#include <sys/wait.h>   // waitpid, wait for the child to finish
#include <sys/mman.h>   // shm_open, mmap, munmap, shm_unlink
#include <sys/stat.h>   // permission flags for shm_open
#include <fcntl.h>      // O_CREAT, O_RDWR flags
using namespace std;    // avoid writing std:: everywhere

// ---------- Demo 1: Shared Memory ----------

void demoSharedMemory() {
    const char *name = "/sentinelos_shm";     // name of the shared memory object
    const size_t SIZE = 256;                  // size of the shared region in bytes

    int fd = shm_open(name, O_CREAT | O_RDWR, 0666);   // create (or open) the shared memory object
    if (fd < 0) { perror("shm_open failed"); return; } // stop if it could not be created
    ftruncate(fd, SIZE);                      // set the size of the shared memory

    // map the shared memory into this process's address space
    char *mem = (char *)mmap(NULL, SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mem == MAP_FAILED) { perror("mmap failed"); return; }  // stop if mapping failed
    mem[0] = '\0';                            // start with an empty message

    pid_t pid = fork();                       // create a child process
    if (pid == 0) {                           // this block runs in the CHILD (the writer)
        strcpy(mem, "Hello from the child process via shared memory!");  // write into shared memory
        munmap(mem, SIZE);                    // child unmaps its view
        _exit(0);                             // child finishes
    } else if (pid > 0) {                     // this block runs in the PARENT (the reader)
        waitpid(pid, NULL, 0);                // wait until the child has written its message
        cout << "Parent read from shared memory: " << mem << endl;  // read what the child wrote
    } else {
        perror("fork failed");                // fork did not work
    }

    munmap(mem, SIZE);                        // parent unmaps the memory
    close(fd);                                // close the file descriptor
    shm_unlink(name);                         // delete the shared memory object from the system
}

// ---------- Demo 2: Message Passing using a Pipe ----------

void demoPipe() {
    int fds[2];                               // fds[0] = read end, fds[1] = write end
    if (pipe(fds) < 0) { perror("pipe failed"); return; }  // create the pipe

    pid_t pid = fork();                       // create a child process
    if (pid == 0) {                           // this block runs in the CHILD (the sender)
        close(fds[0]);                        // child does not read, so close the read end
        const char *msg = "Hello from the child process via pipe!";  // message to send
        write(fds[1], msg, strlen(msg) + 1);  // send the message (+1 includes the end-of-string character)
        close(fds[1]);                        // close the write end
        _exit(0);                             // child finishes
    } else if (pid > 0) {                     // this block runs in the PARENT (the receiver)
        close(fds[1]);                        // parent does not write, so close the write end
        char buf[128];                        // place to store the received message
        ssize_t n = read(fds[0], buf, sizeof(buf));  // wait for and read the message
        if (n > 0) cout << "Parent received from pipe: " << buf << endl;  // show it
        close(fds[0]);                        // close the read end
        waitpid(pid, NULL, 0);                // clean up the finished child
    } else {
        perror("fork failed");                // fork did not work
    }
}

// Called from the main menu
void runIPC() {
    cout << "\n--- Demo 1: Shared Memory ---\n";
    demoSharedMemory();                       // run the shared memory demo
    cout << "\n--- Demo 2: Message Passing (Pipe) ---\n";
    demoPipe();                               // run the pipe demo
    cout << "\nIPC demo finished.\n";
}
