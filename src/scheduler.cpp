#include <iostream>   // cout, cin ke liye
#include <vector>     // processes ki list ke liye
#include <queue>      // Round Robin ki queue ke liye
#include <algorithm>  // sort aur min ke liye
using namespace std;  // std:: baar baar na likhna paray

// ek process ki saari info
struct Proc {
    int id;       // process number (P1, P2...)
    int at;       // arrival time (kab aaya)
    int bt;       // burst time (kitna CPU chahiye)
    int pr;       // priority (chhota number = zyada priority)
    int rem;      // remaining time (Round Robin mein kaam aata hai)
    int ct;       // completion time (kab khatam hua)
    int wt;       // waiting time (kitni der intezar kiya)
    int tat;      // turnaround time (aane se khatam hone tak)
    bool done;    // khatam hua ya nahi
};

// Gantt chart ka ek tukra: kaunsa process kab se kab tak chala
struct Seg {
    int id;       // process number
    int start;    // shuru hone ka time
    int end;      // khatam hone ka time
};

// Gantt chart mein tukra jodta hai (agar wohi process lagatar chala to purane se jod deta hai)
void addSeg(vector<Seg> &g, int id, int s, int e) {
    if (!g.empty() && g.back().id == id && g.back().end == s)  // pichla tukra wohi process hai aur wahin khatam hua
        g.back().end = e;                                      // to usay lamba kar do
    else
        g.push_back({id, s, e});                               // warna naya tukra banao
}

// Gantt chart, table aur averages print karta hai
void showResult(vector<Proc> p, vector<Seg> &g) {
    sort(p.begin(), p.end(), [](const Proc &a, const Proc &b) { return a.id < b.id; });  // id ke hisaab se sort

    cout << "\nGantt Chart:\n";                                // heading
    for (auto &s : g)                                          // har tukra
        cout << "| P" << s.id << " (" << s.start << "-" << s.end << ") ";  // P1 (0-5) jaisa print
    cout << "|\n";                                             // aakhri line

    cout << "\nPID\tAT\tBT\tCT\tTAT\tWT\n";                     // table ki heading
    double totalWt = 0, totalTat = 0;                          // averages ke liye jod
    for (auto &x : p) {                                        // har process ki row
        cout << "P" << x.id << "\t" << x.at << "\t" << x.bt << "\t"
             << x.ct << "\t" << x.tat << "\t" << x.wt << endl; // row print
        totalWt += x.wt;                                       // waiting time jodo
        totalTat += x.tat;                                     // turnaround time jodo
    }
    cout << "\nAverage Waiting Time    = " << totalWt / p.size() << endl;     // average WT
    cout << "Average Turnaround Time = " << totalTat / p.size() << endl;      // average TAT
}

// FCFS (mode 1), SJF (mode 2), Priority (mode 3): teeno non-preemptive hain
void runNonPreemptive(vector<Proc> p, int mode) {
    int n = p.size();                      // kitne processes
    int time = 0;                          // abhi ka time
    int doneCount = 0;                     // kitne khatam ho chuke
    vector<Seg> g;                         // Gantt chart

    while (doneCount < n) {                // sab khatam hone tak
        int best = -1;                     // chuna hua process (abhi koi nahi)
        for (int i = 0; i < n; i++) {      // har process dekho
            if (!p[i].done && p[i].at <= time) {   // jo aa chuka hai aur khatam nahi hua
                if (best == -1) best = i;          // pehla mila to usay chuno
                else {
                    bool better = false;           // kya ye i behtar hai best se?
                    if (mode == 1) better = p[i].at < p[best].at;      // FCFS: jo pehle aaya
                    else if (mode == 2) better = p[i].bt < p[best].bt; // SJF: jiska burst chhota
                    else better = p[i].pr < p[best].pr;                // Priority: jiska number chhota
                    if (better) best = i;          // behtar mila to badal do
                }
            }
        }
        if (best == -1) {                  // koi process abhi aaya hi nahi (CPU idle)
            int nxt = 1000000;             // bohot bara number
            for (int i = 0; i < n; i++)    // agla arrival dhoondo
                if (!p[i].done) nxt = min(nxt, p[i].at);
            time = nxt;                    // time wahan tak aage kar do
            continue;                      // dobara chuno
        }
        int start = time;                  // chalna shuru
        time += p[best].bt;                // poora burst chalao (non-preemptive)
        addSeg(g, p[best].id, start, time);// Gantt mein likho
        p[best].ct = time;                 // completion time
        p[best].tat = p[best].ct - p[best].at;   // turnaround = completion - arrival
        p[best].wt = p[best].tat - p[best].bt;   // waiting = turnaround - burst
        p[best].done = true;               // khatam
        doneCount++;                       // ginti barhao
    }
    showResult(p, g);                      // result dikhao
}

// Round Robin: har process ko quantum jitna time milta hai, phir line ke aakhir mein
void runRoundRobin(vector<Proc> p, int q) {
    int n = p.size();                      // kitne processes
    sort(p.begin(), p.end(), [](const Proc &a, const Proc &b) { return a.at < b.at; });  // arrival ke hisaab se
    for (auto &x : p) x.rem = x.bt;        // shuru mein remaining = burst

    queue<int> rq;                         // ready queue (process ki position store hoti hai)
    int time = 0;                          // abhi ka time
    int next = 0;                          // agla process jo queue mein daalna hai
    int doneCount = 0;                     // kitne khatam hue
    vector<Seg> g;                         // Gantt chart

    while (doneCount < n) {                // sab khatam hone tak
        while (next < n && p[next].at <= time) { rq.push(next); next++; }  // jo aa chuke wo queue mein
        if (rq.empty()) {                  // queue khali hai (CPU idle)
            time = p[next].at;             // agle arrival tak time aage karo
            continue;                      // dobara try
        }
        int i = rq.front();                // queue ka pehla process
        rq.pop();                          // usay nikalo
        int run = min(q, p[i].rem);        // quantum ya bacha hua time, jo chhota ho
        addSeg(g, p[i].id, time, time + run);  // Gantt mein likho
        time += run;                       // time aage
        p[i].rem -= run;                   // remaining kam
        while (next < n && p[next].at <= time) { rq.push(next); next++; }  // chalte chalte jo naye aaye
        if (p[i].rem > 0) rq.push(i);      // abhi kaam baaki hai to line ke aakhir mein
        else {                             // khatam ho gaya
            p[i].ct = time;                // completion time
            p[i].tat = p[i].ct - p[i].at;  // turnaround
            p[i].wt = p[i].tat - p[i].bt;  // waiting
            doneCount++;                   // ginti barhao
        }
    }
    showResult(p, g);                      // result dikhao
}

// menu se yehi function call hota hai
void runScheduler() {
    int n;                                 // processes ki tadaad
    cout << "Kitne processes? ";           // user se pucho
    cin >> n;                              // n padho
    if (n <= 0) { cout << "Galat number\n"; return; }  // galat input par wapas

    vector<Proc> p(n);                     // n processes ki list
    for (int i = 0; i < n; i++) {          // har process ki info lo
        p[i].id = i + 1;                   // P1, P2, P3...
        cout << "P" << p[i].id << " ke liye Arrival Burst Priority likho: ";
        cin >> p[i].at >> p[i].bt >> p[i].pr;  // teen numbers padho
        if (p[i].bt <= 0) { cout << "Burst 0 se bara hona chahiye\n"; return; }  // check
        p[i].rem = p[i].bt;                // remaining = burst
        p[i].done = false;                 // abhi khatam nahi
    }

    int algo;                              // kaunsa algorithm
    cout << "1. FCFS\n2. SJF\n3. Priority\n4. Round Robin\nChoice: ";
    cin >> algo;                           // choice padho

    if (algo >= 1 && algo <= 3) {
        runNonPreemptive(p, algo);         // FCFS / SJF / Priority
    } else if (algo == 4) {
        int q;                             // time quantum
        cout << "Time quantum likho: ";    // user se pucho
        cin >> q;                          // quantum padho
        if (q <= 0) { cout << "Quantum 0 se bara hona chahiye\n"; return; }  // check
        runRoundRobin(p, q);               // Round Robin chalao
    } else {
        cout << "Galat choice\n";          // galat number
    }
}
