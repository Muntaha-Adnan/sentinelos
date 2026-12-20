#include <iostream>   // cout, cin for input and output
#include <vector>     // vector to store the list of processes
#include <queue>      // queue for the Round Robin ready queue
#include <algorithm>  // sort and min
using namespace std;  // avoid writing std:: everywhere

// All information about one process
struct Proc {
    int id;       // process number (P1, P2, ...)
    int at;       // arrival time (when it arrives)
    int bt;       // burst time (how much CPU time it needs)
    int pr;       // priority (smaller number = higher priority)
    int rem;      // remaining time (used by Round Robin)
    int ct;       // completion time (when it finishes)
    int wt;       // waiting time (time spent waiting in the ready queue)
    int tat;      // turnaround time (arrival to completion)
    bool done;    // true once the process has finished
};

// One block of the Gantt chart: which process ran, and when
struct Seg {
    int id;       // process number
    int start;    // time the block starts
    int end;      // time the block ends
};

// Adds a block to the Gantt chart (merges with the previous block if the same process continues)
void addSeg(vector<Seg> &g, int id, int s, int e) {
    if (!g.empty() && g.back().id == id && g.back().end == s)  // same process continuing without a gap
        g.back().end = e;                                      // just extend the previous block
    else
        g.push_back({id, s, e});                               // otherwise start a new block
}

// Prints the Gantt chart, the result table and the averages
void showResult(vector<Proc> p, vector<Seg> &g) {
    sort(p.begin(), p.end(), [](const Proc &a, const Proc &b) { return a.id < b.id; });  // sort by process id

    cout << "\nGantt Chart:\n";                                 // heading
    for (auto &s : g)                                           // go through every block
        cout << "| P" << s.id << " (" << s.start << "-" << s.end << ") ";  // print like P1 (0-5)
    cout << "|\n";                                              // closing bar

    cout << "\nPID\tAT\tBT\tCT\tTAT\tWT\n";                      // table heading
    double totalWt = 0, totalTat = 0;                           // running totals for the averages
    for (auto &x : p) {                                         // one row per process
        cout << "P" << x.id << "\t" << x.at << "\t" << x.bt << "\t"
             << x.ct << "\t" << x.tat << "\t" << x.wt << endl;  // print the row
        totalWt += x.wt;                                        // add waiting time
        totalTat += x.tat;                                      // add turnaround time
    }
    cout << "\nAverage Waiting Time    = " << totalWt / p.size() << endl;   // average waiting time
    cout << "Average Turnaround Time = " << totalTat / p.size() << endl;    // average turnaround time
}

// FCFS (mode 1), SJF (mode 2) and Priority (mode 3); all three are non-preemptive
void runNonPreemptive(vector<Proc> p, int mode) {
    int n = p.size();                      // number of processes
    int time = 0;                          // current time
    int doneCount = 0;                     // how many processes have finished
    vector<Seg> g;                         // Gantt chart

    while (doneCount < n) {                // repeat until every process is finished
        int best = -1;                     // index of the chosen process (none yet)
        for (int i = 0; i < n; i++) {      // check every process
            if (!p[i].done && p[i].at <= time) {   // it has arrived and is not finished
                if (best == -1) best = i;          // first candidate found, take it
                else {
                    bool better = false;           // is process i better than the current best?
                    if (mode == 1) better = p[i].at < p[best].at;       // FCFS: earlier arrival wins
                    else if (mode == 2) better = p[i].bt < p[best].bt;  // SJF: shorter burst wins
                    else better = p[i].pr < p[best].pr;                 // Priority: smaller number wins
                    if (better) best = i;          // switch to the better one
                }
            }
        }
        if (best == -1) {                  // nobody has arrived yet (CPU is idle)
            int nxt = 1000000;             // a very large number
            for (int i = 0; i < n; i++)    // find the next arrival time
                if (!p[i].done) nxt = min(nxt, p[i].at);
            time = nxt;                    // jump the clock forward to that time
            continue;                      // choose again
        }
        int start = time;                  // the process starts now
        time += p[best].bt;                // run it to completion (non-preemptive)
        addSeg(g, p[best].id, start, time);// record it in the Gantt chart
        p[best].ct = time;                 // completion time
        p[best].tat = p[best].ct - p[best].at;   // turnaround = completion - arrival
        p[best].wt = p[best].tat - p[best].bt;   // waiting = turnaround - burst
        p[best].done = true;               // mark as finished
        doneCount++;                       // one more finished
    }
    showResult(p, g);                      // print the results
}

// Round Robin: each process gets at most one time quantum, then goes to the back of the queue
void runRoundRobin(vector<Proc> p, int q) {
    int n = p.size();                      // number of processes
    sort(p.begin(), p.end(), [](const Proc &a, const Proc &b) { return a.at < b.at; });  // sort by arrival time
    for (auto &x : p) x.rem = x.bt;        // at the start, remaining time = burst time

    queue<int> rq;                         // ready queue (stores process positions)
    int time = 0;                          // current time
    int next = 0;                          // next process waiting to be added to the queue
    int doneCount = 0;                     // how many processes have finished
    vector<Seg> g;                         // Gantt chart

    while (doneCount < n) {                // repeat until every process is finished
        while (next < n && p[next].at <= time) { rq.push(next); next++; }  // add everyone who has arrived
        if (rq.empty()) {                  // queue is empty (CPU is idle)
            time = p[next].at;             // jump the clock to the next arrival
            continue;                      // try again
        }
        int i = rq.front();                // take the process at the front of the queue
        rq.pop();                          // remove it from the queue
        int run = min(q, p[i].rem);        // run for one quantum or until it finishes, whichever is smaller
        addSeg(g, p[i].id, time, time + run);  // record it in the Gantt chart
        time += run;                       // move the clock forward
        p[i].rem -= run;                   // reduce the remaining time
        while (next < n && p[next].at <= time) { rq.push(next); next++; }  // add processes that arrived meanwhile
        if (p[i].rem > 0) rq.push(i);      // still has work left, back of the queue
        else {                             // the process has finished
            p[i].ct = time;                // completion time
            p[i].tat = p[i].ct - p[i].at;  // turnaround time
            p[i].wt = p[i].tat - p[i].bt;  // waiting time
            doneCount++;                   // one more finished
        }
    }
    showResult(p, g);                      // print the results
}

// This function is called from the main menu
void runScheduler() {
    int n;                                 // number of processes
    cout << "How many processes? ";        // ask the user
    cin >> n;                              // read n
    if (n <= 0) { cout << "Invalid number\n"; return; }  // reject bad input

    vector<Proc> p(n);                     // list of n processes
    for (int i = 0; i < n; i++) {          // read the details of each process
        p[i].id = i + 1;                   // P1, P2, P3, ...
        cout << "P" << p[i].id << " - enter Arrival Burst Priority: ";
        cin >> p[i].at >> p[i].bt >> p[i].pr;  // read the three numbers
        if (p[i].bt <= 0) { cout << "Burst must be greater than 0\n"; return; }  // validation
        p[i].rem = p[i].bt;                // remaining time = burst time
        p[i].done = false;                 // not finished yet
    }

    int algo;                              // which algorithm to run
    cout << "1. FCFS\n2. SJF\n3. Priority\n4. Round Robin\nChoice: ";
    cin >> algo;                           // read the choice

    if (algo >= 1 && algo <= 3) {
        runNonPreemptive(p, algo);         // FCFS / SJF / Priority
    } else if (algo == 4) {
        int q;                             // time quantum
        cout << "Enter time quantum: ";    // ask the user
        cin >> q;                          // read the quantum
        if (q <= 0) { cout << "Quantum must be greater than 0\n"; return; }  // validation
        runRoundRobin(p, q);               // run Round Robin
    } else {
        cout << "Invalid choice\n";        // wrong number
    }
}
