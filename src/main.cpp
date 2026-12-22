#include <iostream>        // cout, cin for input and output
#include <iomanip>         // setw, left for aligned columns
#include <fstream>         // read the /proc files
#include <string>          // string type
#include <vector>          // list of process IDs
#include <algorithm>       // sort
#include <thread>          // sleep between CPU readings
#include <chrono>          // sleep durations
#include <dirent.h>        // opendir, readdir to look inside /proc
#include <unistd.h>        // fork, execlp
#include <signal.h>        // kill, SIGTERM
#include <sys/wait.h>      // waitpid, clean up finished child processes
#include <sys/resource.h>  // setpriority
#include <sys/statvfs.h>   // disk information
using namespace std;       // avoid writing std:: everywhere

// Functions that are written in the other source files
void runScheduler();         // scheduler.cpp
void runConcurrency();       // concurrency.cpp
void runIPC();               // ipc.cpp
void runResourceManager();   // resource.cpp
void runSecurity();          // security.cpp

// ---------- Module 1: System Monitor ----------

// Reads the idle and total CPU time from /proc/stat
void cpuTimes(long &idle, long &total) {
    ifstream f("/proc/stat");                        // open the CPU statistics file
    string s;                                        // first word ("cpu"), ignored
    long u, n, sy, id, io, irq, sirq, st;            // the different CPU time counters
    f >> s >> u >> n >> sy >> id >> io >> irq >> sirq >> st;  // read all values
    idle = id + io;                                  // idle time = idle + iowait
    total = u + n + sy + id + io + irq + sirq + st;  // sum of all counters
}

void showMonitor() {
    long i1, t1, i2, t2;                             // two readings
    cpuTimes(i1, t1);                                // first reading
    this_thread::sleep_for(chrono::seconds(1));      // wait 1 second
    cpuTimes(i2, t2);                                // second reading
    // CPU usage in percent from the difference of the two readings
    cout << "CPU: " << 100.0 * (1.0 - (double)(i2 - i1) / (t2 - t1)) << " %" << endl;

    ifstream m("/proc/meminfo");                     // open the memory file
    string k, u;                                     // k = name, u = unit
    long total, freeMem, avail;                      // MemTotal, MemFree, MemAvailable
    m >> k >> total >> u;                            // read MemTotal
    m >> k >> freeMem >> u;                          // read MemFree
    m >> k >> avail >> u;                            // read MemAvailable
    cout << "RAM used: " << (total - avail) / 1024 << " MB of " << total / 1024 << " MB" << endl;

    struct statvfs d;                                // disk information structure
    statvfs("/", &d);                                // fill it for the root disk (system call)
    cout << "Disk free: " << d.f_bavail * d.f_frsize / 1000000000 << " GB of "
         << d.f_blocks * d.f_frsize / 1000000000 << " GB" << endl;
}

// ---------- Module 2: Process Management ----------

// Returns true if the text contains only digits (process folders in /proc are named by PID)
bool isNumber(const string &s) {
    if (s.empty()) return false;                     // an empty name is not a number
    for (char c : s)                                 // check every character
        if (c < '0' || c > '9') return false;        // a non-digit was found
    return true;                                     // all characters were digits
}

// Lists the 25 newest processes (highest PIDs)
void listProcesses() {
    waitpid(-1, NULL, WNOHANG);                      // clean up finished child processes (zombies)
    DIR *dir = opendir("/proc");                     // open the /proc folder
    if (!dir) { cout << "Cannot open /proc\n"; return; }   // stop if it cannot be opened

    vector<int> pids;                                // all process IDs found
    struct dirent *e;                                // one entry of the folder
    while ((e = readdir(dir)) != NULL) {             // go through every entry
        string name = e->d_name;                     // name of the entry
        if (isNumber(name)) pids.push_back(stoi(name));    // keep it if it is a PID
    }
    closedir(dir);                                   // close the folder

    sort(pids.begin(), pids.end());                  // sort PIDs in increasing order
    size_t start = pids.size() > 25 ? pids.size() - 25 : 0;   // show only the last 25 (newest)

    cout << left << setw(8) << "PID" << setw(28) << "NAME" << setw(8) << "STATE" << "MEM(KB)" << endl;
    for (size_t i = start; i < pids.size(); i++) {   // print one row per process
        string pid = to_string(pids[i]);             // PID as text

        string name = "?";                           // process name
        ifstream c("/proc/" + pid + "/comm");        // the name is stored in this file
        getline(c, name);                            // read the name

        string state = "?", line;                    // process state (R, S, Z, ...)
        long mem = 0;                                // resident memory in KB
        ifstream st("/proc/" + pid + "/status");     // the status file
        while (getline(st, line)) {                  // read it line by line
            if (line.rfind("State:", 0) == 0)        // the line starts with "State:"
                state = line.substr(7, 1);           // take the first letter of the state
            if (line.rfind("VmRSS:", 0) == 0)        // the line starts with "VmRSS:"
                mem = stol(line.substr(6));          // take the number (in kB)
        }
        cout << left << setw(8) << pid << setw(28) << name << setw(8) << state << mem << endl;
    }
}

// Starts a new process using fork and exec
void startProcess() {
    string prog, arg;                                // program name and its argument
    cout << "Enter command and argument (example: sleep 100): ";   // ask the user
    cin >> prog >> arg;                              // read two words
    pid_t pid = fork();                              // create a copy of this process (the child)
    if (pid == 0) {                                  // this block runs in the child
        execlp(prog.c_str(), prog.c_str(), arg.c_str(), (char *)NULL);   // replace the child with the new program
        perror("exec failed");                       // only reached if exec did not work
        _exit(1);                                    // end the child
    } else if (pid > 0) {                            // this block runs in the parent
        cout << "Process started, PID = " << pid << endl;   // show the child's PID
    } else {
        cout << "fork failed\n";                     // fork did not work
    }
}

// Stops a process
void killProcess() {
    int pid;                                         // PID of the process to stop
    cout << "Enter PID: ";                           // ask the user
    cin >> pid;                                      // read the PID
    if (kill(pid, SIGTERM) == 0)                     // SIGTERM asks the process to terminate normally
        cout << "Signal sent\n";                     // success
    else
        perror("kill failed");                       // wrong PID or no permission
}

// Changes the priority (nice value) of a process
void changePriority() {
    int pid, nice;                                   // PID and the new nice value
    cout << "Enter PID: ";                           // ask for the PID
    cin >> pid;                                      // read the PID
    cout << "Enter nice value (0 to 19, larger number = lower priority): ";   // ask for the value
    cin >> nice;                                     // read the nice value
    if (setpriority(PRIO_PROCESS, pid, nice) == 0)   // set the priority (system call)
        cout << "Priority changed\n";                // success
    else
        perror("setpriority failed");                // failed
}

// ---------- Main Menu ----------
int main() {
    int choice = -1;                                 // the user's choice
    while (choice != 0) {                            // repeat until the user chooses 0
        cout << "\n===== SentinelOS =====\n";        // title
        cout << "1. System Monitor\n";
        cout << "2. List Processes\n";
        cout << "3. Start Process\n";
        cout << "4. Kill Process\n";
        cout << "5. Change Priority\n";
        cout << "6. CPU Scheduler\n";
        cout << "7. Concurrency Demo\n";
        cout << "8. IPC Demo\n";
        cout << "9. Resource Manager\n";
        cout << "10. Security and Audit\n";
        cout << "0. Exit\n";
        cout << "Choice: ";                          // ask for the choice
        cin >> choice;                               // read the choice
        switch (choice) {                            // run the chosen module
            case 1: showMonitor(); break;
            case 2: listProcesses(); break;
            case 3: startProcess(); break;
            case 4: killProcess(); break;
            case 5: changePriority(); break;
            case 6: runScheduler(); break;
            case 7: runConcurrency(); break;
            case 8: runIPC(); break;
            case 9: runResourceManager(); break;
            case 10: runSecurity(); break;
            case 0: cout << "Bye!\n"; break;
            default: cout << "Invalid choice\n";     // wrong number
        }
    }
    return 0;                                        // program ends normally
}
