#include <iostream>    // cout, cin for input and output
#include <fstream>     // activity log file
#include <string>      // string type
#include <ctime>       // timestamps
#include <dirent.h>    // opendir, readdir to scan a folder
#include <sys/stat.h>  // stat, lstat, permission flags, mkdir
#include <unistd.h>    // getuid
using namespace std;   // avoid writing std:: everywhere

// Current date and time as text
static string nowStr() {
    time_t t = time(nullptr);                         // current time
    char buf[32];                                     // text buffer
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));   // format it
    return string(buf);                               // return as string
}

// Adds one line to the activity log (the audit trail)
static void logActivity(const string &msg) {
    mkdir("logs", 0755);                              // create the logs folder if missing
    ofstream f("logs/activity.log", ios::app);        // open in append mode
    f << "[" << nowStr() << "] " << msg << endl;      // timestamp + message
}

// Converts permission bits to text like rwxr-xr-x
static string permString(mode_t m) {
    string s = "---------";                           // start with no permissions
    if (m & S_IRUSR) s[0] = 'r';                      // owner read
    if (m & S_IWUSR) s[1] = 'w';                      // owner write
    if (m & S_IXUSR) s[2] = 'x';                      // owner execute
    if (m & S_IRGRP) s[3] = 'r';                      // group read
    if (m & S_IWGRP) s[4] = 'w';                      // group write
    if (m & S_IXGRP) s[5] = 'x';                      // group execute
    if (m & S_IROTH) s[6] = 'r';                      // others read
    if (m & S_IWOTH) s[7] = 'w';                      // others write
    if (m & S_IXOTH) s[8] = 'x';                      // others execute
    return s;                                         // return the text
}

// Option 1: show the permissions of one file
static void checkFilePermissions() {
    string path;                                      // file to check
    cout << "Enter file path: ";
    cin >> path;                                      // read the path
    struct stat st;                                   // file information
    if (stat(path.c_str(), &st) != 0) {               // could not read the file information
        cout << "Cannot access this file\n";
        logActivity("Permission check failed: " + path);
        return;
    }
    cout << "Permissions: " << permString(st.st_mode) << "  Owner UID: " << st.st_uid << endl;
    if (st.st_mode & S_IWOTH)                         // anyone can write to it
        cout << "WARNING: this file is writable by everyone\n";
    else
        cout << "OK: not writable by everyone\n";
    logActivity("Permission check: " + path);
}

// Option 2: scan a folder for files that everyone can write to
static void scanFolder() {
    string path;                                      // folder to scan
    cout << "Enter folder path (example: src): ";
    cin >> path;                                      // read the path
    DIR *dir = opendir(path.c_str());                 // open the folder
    if (!dir) {                                       // folder could not be opened
        cout << "Cannot open this folder\n";
        logActivity("Folder scan failed: " + path);
        return;
    }
    int found = 0, total = 0;                         // counters
    struct dirent *e;                                 // one entry of the folder
    while ((e = readdir(dir)) != NULL) {              // go through every entry
        string name = e->d_name;                      // entry name
        if (name == "." || name == "..") continue;    // skip the special entries
        string full = path + "/" + name;              // full path of the entry
        struct stat st;                               // file information
        if (lstat(full.c_str(), &st) != 0) continue;  // skip if unreadable
        if (!S_ISREG(st.st_mode)) continue;           // only look at regular files
        total++;                                      // count scanned files
        if (st.st_mode & S_IWOTH) {                   // writable by everyone
            cout << "WARNING: " << full << " (" << permString(st.st_mode) << ")" << endl;
            found++;
        }
    }
    closedir(dir);                                    // close the folder
    cout << "Scanned " << total << " files, " << found << " risky.\n";
    logActivity("Folder scan: " + path + " (" + to_string(found) + " risky files)");
}

// Option 3: a few basic checks of the whole system
static void systemSecurityCheck() {
    cout << "\n--- System security check ---\n";
    if (getuid() == 0)                                // user id 0 means root
        cout << "WARNING: program is running as root\n";
    else
        cout << "OK: running as a normal user\n";

    struct stat st;                                   // file information
    if (stat("/etc/shadow", &st) == 0) {              // the password hash file
        if (st.st_mode & S_IROTH) cout << "WARNING: /etc/shadow is readable by everyone\n";
        else cout << "OK: /etc/shadow is protected (" << permString(st.st_mode) << ")\n";
    }
    if (stat("/etc/passwd", &st) == 0) {              // the user list file
        if (st.st_mode & (S_IWGRP | S_IWOTH)) cout << "WARNING: /etc/passwd is writable by group or others\n";
        else cout << "OK: /etc/passwd is not writable by group or others\n";
    }
    if (stat("/tmp", &st) == 0) {                     // the shared temp folder
        if (st.st_mode & S_ISVTX) cout << "OK: /tmp has the sticky bit set\n";
        else cout << "WARNING: /tmp has no sticky bit\n";
    }
    logActivity("System security check run");
}

// Option 4: print the activity log
static void viewLog() {
    ifstream f("logs/activity.log");                  // open the log file
    if (!f) { cout << "No activity log yet\n"; return; }   // file does not exist yet
    string line;                                      // one line of the log
    cout << "\n--- Activity log ---\n";
    while (getline(f, line)) cout << line << endl;    // print every line
}

// Called from the main menu
void runSecurity() {
    int c = -1;                                       // sub-menu choice
    while (c != 0) {                                  // repeat until the user chooses 0
        cout << "\n--- Security & Audit ---\n";
        cout << "1. Check file permissions\n2. Scan folder for risky files\n";
        cout << "3. System security check\n4. View activity log\n0. Back\nChoice: ";
        cin >> c;                                     // read the choice
        switch (c) {
            case 1: checkFilePermissions(); break;
            case 2: scanFolder(); break;
            case 3: systemSecurityCheck(); break;
            case 4: viewLog(); break;
            case 0: break;
            default: cout << "Invalid choice\n";
        }
    }
}
