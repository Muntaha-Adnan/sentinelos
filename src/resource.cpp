#include <iostream>    // cout, cin for input and output
#include <fstream>     // read /proc files and write the alert log
#include <string>      // string type
#include <thread>      // sleep between checks
#include <chrono>      // sleep durations
#include <ctime>       // time, strftime for timestamps
#include <cstdlib>     // system() to run the cleanup script
#include <sys/statvfs.h>  // disk information
#include <sys/stat.h>     // mkdir to create the logs folder
using namespace std;   // avoid writing std:: everywhere

// Reads the total and idle CPU time from /proc/stat
static void readCpu(long &idle, long &total) {
    ifstream f("/proc/stat");                         // open the CPU statistics file
    string s;                                         // first word ("cpu"), ignored
    long u, n, sy, id, io, irq, sirq, st;             // the different CPU time counters
    f >> s >> u >> n >> sy >> id >> io >> irq >> sirq >> st;   // read all values
    idle = id + io;                                   // idle time = idle + iowait
    total = u + n + sy + id + io + irq + sirq + st;   // sum of all counters
}

// CPU usage in percent, measured over 1 second
static double cpuUsage() {
    long i1, t1, i2, t2;                              // two readings
    readCpu(i1, t1);                                  // first reading
    this_thread::sleep_for(chrono::seconds(1));       // wait 1 second
    readCpu(i2, t2);                                  // second reading
    return 100.0 * (1.0 - (double)(i2 - i1) / (t2 - t1));   // usage from the difference
}

// RAM usage in percent, from /proc/meminfo
static double ramUsage() {
    ifstream m("/proc/meminfo");                      // open the memory file
    string k, u;                                      // k = name, u = unit
    long total, freeMem, avail;                       // MemTotal, MemFree, MemAvailable
    m >> k >> total >> u;                             // read MemTotal
    m >> k >> freeMem >> u;                           // read MemFree
    m >> k >> avail >> u;                             // read MemAvailable
    return 100.0 * (total - avail) / total;           // used percent
}

// Disk usage of "/" in percent, using the statvfs system call
static double diskUsage() {
    struct statvfs d;                                 // disk information structure
    statvfs("/", &d);                                 // fill it for the root disk
    return 100.0 * (1.0 - (double)d.f_bavail / d.f_blocks);   // used percent
}

// Current date and time as text, used in the log
static string nowStr() {
    time_t t = time(nullptr);                         // current time
    char buf[32];                                     // text buffer
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));   // format it
    return string(buf);                               // return as string
}

// Performs the configured action when a limit is crossed
// action 1 = warn only, 2 = warn + write to log, 3 = warn + log + run cleanup (only for disk alerts)
static void doAction(int action, const string &msg, bool isDisk) {
    cout << "ALERT: " << msg << endl;                 // always show the warning
    if (action >= 2) {                                // log the alert to a file
        mkdir("logs", 0755);                          // create the logs folder if missing
        ofstream f("logs/alerts.log", ios::app);      // open the log file in append mode
        f << "[" << nowStr() << "] " << msg << endl;  // write one line with a timestamp
    }
    if (action == 3 && isDisk) {                      // automatic action for a disk alert
        cout << "Running cleanup script...\n";        // tell the user
        system("bash scripts/cleanup.sh");            // free some space
    }
}

// Called from the main menu
void runResourceManager() {
    double cpuLimit, ramLimit, diskLimit;             // alert thresholds in percent
    int action, checks;                               // chosen action and number of checks

    cout << "CPU limit % (example 80): ";             // ask for the CPU threshold
    cin >> cpuLimit;
    cout << "RAM limit % (example 80): ";             // ask for the RAM threshold
    cin >> ramLimit;
    cout << "Disk limit % (example 90): ";            // ask for the disk threshold
    cin >> diskLimit;
    cout << "Action when a limit is crossed\n1. Warn only\n2. Warn + write to log\n3. Warn + log + run cleanup (disk only)\nChoice: ";
    cin >> action;                                    // ask for the action
    cout << "How many checks (each takes about 3 seconds)? ";
    cin >> checks;                                    // ask for the number of checks
    if (action < 1 || action > 3 || checks <= 0) {    // simple validation
        cout << "Invalid input\n";
        return;
    }

    for (int i = 1; i <= checks; i++) {               // repeat the monitoring loop
        double cpu = cpuUsage();                      // measure CPU (takes 1 second)
        double ram = ramUsage();                      // measure RAM
        double disk = diskUsage();                    // measure disk
        cout << "Check " << i << ": CPU " << cpu << "%  RAM " << ram << "%  Disk " << disk << "%" << endl;

        if (cpu > cpuLimit)   doAction(action, "CPU usage " + to_string((int)cpu) + "% is above limit " + to_string((int)cpuLimit) + "%", false);
        if (ram > ramLimit)   doAction(action, "RAM usage " + to_string((int)ram) + "% is above limit " + to_string((int)ramLimit) + "%", false);
        if (disk > diskLimit) doAction(action, "Disk usage " + to_string((int)disk) + "% is above limit " + to_string((int)diskLimit) + "%", true);

        this_thread::sleep_for(chrono::seconds(2));   // pause before the next check
    }
    cout << "Monitoring finished.\n";
}
