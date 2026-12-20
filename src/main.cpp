#include <iostream>        // cout, cin ke liye
#include <fstream>         // /proc ki files padhne ke liye
#include <string>          // string type
#include <thread>          // sleep ke liye
#include <chrono>          // 1 second ka wait
#include <dirent.h>        // /proc folder ke andar dekhne ke liye (opendir, readdir)
#include <unistd.h>        // fork, execlp
#include <signal.h>        // kill, SIGTERM
#include <sys/wait.h>      // waitpid (khatam hue process saaf karne ke liye)
#include <sys/resource.h>  // setpriority
#include <sys/statvfs.h>   // disk ki info
using namespace std;    
void runScheduler();  
void runConcurrency(); 
void runIPC(); 
void runResourceManager();   // written in resource.cpp
void runSecurity();          // written in security.cpp// written in ipc.cpp// written in concurrency.cpp// scheduler.cpp mein likha hai  // std:: baar baar na likhna paray

// ---------- Phase 3: System Monitor ----------

// /proc/stat se CPU ka idle aur total time padhta hai
void cpuTimes(long &idle, long &total) {
    ifstream f("/proc/stat");                        // CPU time wali file kholo
    string s;                                        // pehla lafz "cpu" ignore karne ke liye
    long u, n, sy, id, io, irq, sirq, st;            // CPU ke alag alag time
    f >> s >> u >> n >> sy >> id >> io >> irq >> sirq >> st;  // sab values padho
    idle = id + io;                                  // idle = idle + iowait
    total = u + n + sy + id + io + irq + sirq + st;  // sab ka jod
}

void showMonitor() {
    long i1, t1, i2, t2;                             // do readings
    cpuTimes(i1, t1);                                // pehli reading
    this_thread::sleep_for(chrono::seconds(1));      // 1 second ruko
    cpuTimes(i2, t2);                                // doosri reading
    // farq se CPU usage percent
    cout << "CPU: " << 100.0 * (1.0 - (double)(i2 - i1) / (t2 - t1)) << " %" << endl;

    ifstream m("/proc/meminfo");                     // RAM ki file
    string k, u;                                     // k = naam, u = unit
    long total, freeMem, avail;                      // Total, Free, Available
    m >> k >> total >> u;                            // MemTotal
    m >> k >> freeMem >> u;                          // MemFree
    m >> k >> avail >> u;                            // MemAvailable
    cout << "RAM used: " << (total - avail) / 1024 << " MB of " << total / 1024 << " MB" << endl;

    struct statvfs d;                                // disk info structure
    statvfs("/", &d);                                // root disk ki info (system call)
    cout << "Disk free: " << d.f_bavail * d.f_frsize / 1000000000 << " GB of "
         << d.f_blocks * d.f_frsize / 1000000000 << " GB" << endl;
}

// ---------- Phase 4: Process Management ----------

// check karta hai ke naam sirf numbers ka hai (/proc mein process folders ke naam PID hote hain)
bool isNumber(const string &s) {
    if (s.empty()) return false;                     // khali naam number nahi
    for (char c : s)                                 // har character dekho
        if (c < '0' || c > '9') return false;        // koi non-digit mila to number nahi
    return true;                                     // sab digits the
}

// processes ki list dikhata hai (pehle 25)
void listProcesses() {
    waitpid(-1, NULL, WNOHANG);                      // khatam hue child processes (zombie) saaf karo
    DIR *dir = opendir("/proc");                     // /proc folder kholo
    if (!dir) { cout << "/proc nahi khula\n"; return; }  // khul na saka to wapas
    cout << "PID\tNAME\t\tSTATE\tMEM(KB)\n";          // heading
    struct dirent *e;                                // folder ki ek entry
    int count = 0;                                   // kitne dikha chuke
    while ((e = readdir(dir)) != NULL && count < 25) {   // entries ek ek karke, max 25
        string pid = e->d_name;                      // entry ka naam
        if (!isNumber(pid)) continue;                // PID nahi hai to chhod do

        string name = "?";                           // process ka naam
        ifstream c("/proc/" + pid + "/comm");        // naam is file mein hota hai
        getline(c, name);                            // naam padho

        string state = "?", line;                    // state (R, S, Z...)
        long mem = 0;                                // memory KB mein
        ifstream st("/proc/" + pid + "/status");     // status file
        while (getline(st, line)) {                  // line by line padho
            if (line.rfind("State:", 0) == 0)        // line "State:" se shuru hai
                state = line.substr(7, 1);           // pehla letter lo (R/S/Z..)
            if (line.rfind("VmRSS:", 0) == 0)        // line "VmRSS:" se shuru hai
                mem = stol(line.substr(6));          // number nikalo (kB)
        }
        cout << pid << "\t" << name << "\t\t" << state << "\t" << mem << endl;  // ek row print
        count++;                                     // ginti barhao
    }
    closedir(dir);                                   // folder band karo
}

// naya process banata hai (fork + exec)
void startProcess() {
    string prog, arg;                                // program ka naam aur uska argument
    cout << "Command likho (maslan: sleep 100): ";   // user se command lo
    cin >> prog >> arg;                              // do lafz padho
    pid_t pid = fork();                              // process ki copy banao (child)
    if (pid == 0) {                                  // yeh code child mein chalta hai
        execlp(prog.c_str(), prog.c_str(), arg.c_str(), (char *)NULL);  // child ko naye program se badal do
        perror("exec fail");                         // yahan tabhi pohnchte hain jab exec fail ho
        _exit(1);                                    // child band
    } else if (pid > 0) {                            // yeh code parent mein chalta hai
        cout << "Process shuru hua, PID = " << pid << endl;  // child ka PID dikhao
    } else {
        cout << "fork fail hua\n";                   // fork nakam
    }
}

// process ko band karta hai
void killProcess() {
    int pid;                                         // kis process ko band karna hai
    cout << "PID likho: ";                           // user se PID lo
    cin >> pid;                                      // PID padho
    if (kill(pid, SIGTERM) == 0)                     // SIGTERM = naram tareeqe se band karne ka signal
        cout << "Signal bhej diya\n";                // kamyab
    else
        perror("kill fail");                         // nakam (galat PID ya permission nahi)
}

// process ki priority (nice value) badalta hai
void changePriority() {
    int pid, nice;                                   // PID aur nayi nice value
    cout << "PID likho: ";                           // PID lo
    cin >> pid;                                      // PID padho
    cout << "Nice value likho (0 se 19, bara number = kam priority): ";  // nice value lo
    cin >> nice;                                     // nice padho
    if (setpriority(PRIO_PROCESS, pid, nice) == 0)   // priority set karo (system call)
        cout << "Priority badal gayi\n";             // kamyab
    else
        perror("setpriority fail");                  // nakam
}

// ---------- Main Menu ----------
int main() {
    int choice = -1;                                 // user ka choice
    while (choice != 0) {                            // 0 dabane tak chalta raho
        cout << "\n===== SentinelOS =====\n";        // title
        cout << "1. System Monitor\n";               // Phase 3
        cout << "2. List Processes\n";               // Phase 4
        cout << "3. Start Process\n";                // Phase 4
        cout << "4. Kill Process\n";                 // Phase 4
        cout << "5. Change Priority\n";   
                cout << "6. CPU Scheduler\n";  
                cout << "7. Concurrency Demo\n";
                cout << "8. IPC Demo\n";
                cout << "9. Resource Manager\n";
        cout << "10. Security and Audit\n";// Phase 5 // Phase 4
        cout << "0. Exit\n";                         // band karo
        cout << "Choice: ";                          // input maango
        cin >> choice;                               // choice padho
        switch (choice) {                            // choice ke mutabiq kaam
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
            
            default: cout << "Galat choice\n";       // galat number
        }
    }
    return 0;                                        // program khatam
}
