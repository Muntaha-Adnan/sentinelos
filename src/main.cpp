#include <iostream>        // cout ke liye
#include <fstream>         // file padhne ke liye (/proc files)
#include <string>          // string type
#include <thread>          // sleep ke liye
#include <chrono>          // 1 second ka wait
#include <sys/statvfs.h>   // disk ki info ke liye
using namespace std;       // std:: baar baar na likhna paray

// /proc/stat se CPU ka idle aur total time padhta hai
void cpuTimes(long &idle, long &total) {
    ifstream f("/proc/stat");                 // CPU time wali file kholo
    string s;                                 // pehla lafz ("cpu") ignore karne ke liye
    long u, n, sy, id, io, irq, sirq, st;     // CPU ke alag alag time
    f >> s >> u >> n >> sy >> id >> io >> irq >> sirq >> st;  // sab values padho
    idle = id + io;                           // idle time = idle + iowait
    total = u + n + sy + id + io + irq + sirq + st;  // sab ka jod
}

int main() {
    long i1, t1, i2, t2;                      // do baar ke readings
    cpuTimes(i1, t1);                         // pehli reading
    this_thread::sleep_for(chrono::seconds(1));  // 1 second ruko
    cpuTimes(i2, t2);                         // doosri reading
    // farq se CPU usage percent nikalo
    cout << "CPU: " << 100.0 * (1.0 - (double)(i2 - i1) / (t2 - t1)) << " %" << endl;

    ifstream m("/proc/meminfo");              // RAM ki file kholo
    string k, u;                              // k = naam, u = unit (kB)
    long total, freeMem, avail;               // Total, Free, Available
    m >> k >> total >> u;                     // MemTotal
    m >> k >> freeMem >> u;                   // MemFree
    m >> k >> avail >> u;                     // MemAvailable
    // used = total - available, kB ko MB banane ke liye 1024 se divide
    cout << "RAM used: " << (total - avail) / 1024 << " MB of " << total / 1024 << " MB" << endl;

    struct statvfs d;                         // disk info ka structure
    statvfs("/", &d);                         // root disk ki info lo (system call)
    cout << "Disk free: " << d.f_bavail * d.f_frsize / 1000000000 << " GB of "
         << d.f_blocks * d.f_frsize / 1000000000 << " GB" << endl;
    return 0;                                 // program khatam
}
