#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <algorithm>
using namespace std;

const int MAX = 100;       // maximum tasks
const int MAX_DEPS = 500;  // maximum dependencies
const int BIG = 100000;    // upper limit for task ID input

struct Task {
    int id;
    string title;
    string subject;
    int priority;   // 1 (low) to 5 (high)
    int deadline;   // days from today
    int hours;      // estimated hours
    bool done;
};

struct Dependency {
    int pre;    // this task must be finished first
    int task;   // then this task can be done
};

Task tasks[MAX];
Dependency deps[MAX_DEPS];

int taskCount = 0;
int depCount = 0;
int nextId = 1;

const string FILE_NAME = "tasks.txt";

// ---------------- INPUT FUNCTIONS ----------------

// Read a number between lo and hi (keeps asking until valid)
int readInt(string prompt, int lo, int hi) {
    int x;

    while (true) {
        cout << prompt;

        if (cin >> x && x >= lo && x <= hi) {
            cin.ignore(1000, '\n');
            return x;
        }

        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Invalid input. Try again.\n";
    }
}

// Read a non-empty line of text
string readLine(string prompt) {
    string s;

    while (true) {
        cout << prompt;
        getline(cin, s);

        if (s.length() > 0)
            return s;

        cout << "Input cannot be empty. Try again.\n";
    }
}

// ---------------- BINARY SEARCH ----------------
// Tasks are always stored in increasing ID order,
// so binary search works on the tasks array.

int findIndexById(int id) {
    int low = 0;
    int high = taskCount - 1;

    while (low <= high) {
        int mid = (low + high) / 2;

        if (tasks[mid].id == id)
            return mid;
        else if (tasks[mid].id < id)
            low = mid + 1;
        else
            high = mid - 1;
    }

    return -1;   // not found
}

// ---------------- MERGE SORT ----------------

// true if a should come before b:
// earlier deadline first, if same then higher priority first
bool moreUrgent(Task a, Task b) {
    if (a.deadline != b.deadline)
        return a.deadline < b.deadline;

    return a.priority > b.priority;
}

// Merge two sorted parts: [left..mid] and [mid+1..right]
void merge(Task arr[], Task temp[], int left, int mid, int right) {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (moreUrgent(arr[j], arr[i]))
            temp[k++] = arr[j++];
        else
            temp[k++] = arr[i++];
    }

    while (i <= mid)
        temp[k++] = arr[i++];

    while (j <= right)
        temp[k++] = arr[j++];

    for (int x = left; x <= right; x++)
        arr[x] = temp[x];
}

void mergeSort(Task arr[], Task temp[], int left, int right) {
    if (left >= right)
        return;

    int mid = (left + right) / 2;

    mergeSort(arr, temp, left, mid);
    mergeSort(arr, temp, mid + 1, right);
    merge(arr, temp, left, mid, right);
}

// ---------------- DISPLAY ----------------

void printHeader() {
    cout << left
         << setw(5)  << "ID"
         << setw(24) << "Title"
         << setw(14) << "Subject"
         << setw(6)  << "Pri"
         << setw(10) << "Deadline"
         << setw(7)  << "Hours"
         << "Status\n";

    cout << "--------------------------------------------------------------------------\n";
}

void printTask(Task t) {
    // Cut long text so the table stays neat
    string title = t.title;
    string subject = t.subject;

    if (title.length() > 21)
        title = title.substr(0, 21) + "~";

    if (subject.length() > 11)
        subject = subject.substr(0, 11) + "~";

    string status = "Pending";
    if (t.done)
        status = "DONE";

    cout << left
         << setw(5)  << t.id
         << setw(24) << title
         << setw(14) << subject
         << setw(6)  << t.priority
         << setw(10) << (to_string(t.deadline) + "d")
         << setw(7)  << t.hours
         << status << "\n";
}

void viewAll() {
    if (taskCount == 0) {
        cout << "No tasks yet.\n";
        return;
    }

    // Sort a copy, so the original order (by ID) stays safe
    Task copy[MAX];
    Task temp[MAX];

    for (int i = 0; i < taskCount; i++)
        copy[i] = tasks[i];

    mergeSort(copy, temp, 0, taskCount - 1);

    cout << "\nAll tasks (most urgent first):\n";
    printHeader();

    for (int i = 0; i < taskCount; i++)
        printTask(copy[i]);
}

// ---------------- ADD TASK ----------------

void addTask() {
    if (taskCount == MAX) {
        cout << "Task limit reached.\n";
        return;
    }

    Task t;

    t.id = nextId;
    nextId++;

    t.title = readLine("Title: ");
    t.subject = readLine("Subject: ");
    t.priority = readInt("Priority (1-5): ", 1, 5);
    t.deadline = readInt("Deadline in days (0-365): ", 0, 365);
    t.hours = readInt("Estimated hours (1-24): ", 1, 24);
    t.done = false;

    tasks[taskCount] = t;
    taskCount++;

    cout << "Task added with ID " << t.id << ".\n";
}

// ---------------- SEARCH TASK ----------------

void searchTask() {
    int id = readInt("Enter task ID: ", 1, BIG);

    int index = findIndexById(id);

    if (index == -1) {
        cout << "Task not found.\n";
        return;
    }

    printHeader();
    printTask(tasks[index]);
}

// ---------------- PREREQUISITE CHECK ----------------

// Collects unfinished prerequisites of task 'id' into missing[].
// Returns true if all prerequisites are done.
bool prereqsDone(int id, int missing[], int &count) {
    count = 0;

    for (int i = 0; i < depCount; i++) {
        if (deps[i].task == id) {
            int index = findIndexById(deps[i].pre);

            if (index != -1 && !tasks[index].done) {
                missing[count] = deps[i].pre;
                count++;
            }
        }
    }

    return count == 0;
}

// ---------------- MARK TASK DONE ----------------

void markDone() {
    int id = readInt("Enter task ID: ", 1, BIG);

    int index = findIndexById(id);

    if (index == -1) {
        cout << "Task not found.\n";
        return;
    }

    int missing[MAX];
    int count;

    if (!prereqsDone(id, missing, count)) {
        cout << "Finish these tasks first: ";

        for (int i = 0; i < count; i++)
            cout << missing[i] << " ";

        cout << "\n";
        return;
    }

    tasks[index].done = true;
    cout << "Task marked as done!\n";
}

// ---------------- DELETE TASK ----------------

void deleteTask() {
    int id = readInt("Enter task ID: ", 1, BIG);

    int index = findIndexById(id);

    if (index == -1) {
        cout << "Task not found.\n";
        return;
    }

    // Shift the remaining tasks one step to the left
    for (int i = index; i < taskCount - 1; i++)
        tasks[i] = tasks[i + 1];

    taskCount--;

    // Remove dependencies that use this task
    int k = 0;

    for (int i = 0; i < depCount; i++) {
        if (deps[i].pre != id && deps[i].task != id) {
            deps[k] = deps[i];
            k++;
        }
    }

    depCount = k;

    cout << "Task deleted.\n";
}

// ---------------- PRIORITY QUEUE USING HEAP ----------------
// The heap stores task INDEXES. The most urgent task is at heap[0].

int heap[MAX];
int heapSize = 0;

// true if task at index a is more urgent than task at index b
bool moreUrgentIndex(int a, int b) {
    return moreUrgent(tasks[a], tasks[b]);
}

// Add a task index into the heap
void heapPush(int index) {
    int i = heapSize;
    heap[i] = index;
    heapSize++;

    // Move up while it is more urgent than its parent
    while (i > 0) {
        int parent = (i - 1) / 2;

        if (moreUrgentIndex(heap[i], heap[parent])) {
            swap(heap[i], heap[parent]);
            i = parent;
        } else {
            break;
        }
    }
}

// Remove and return the most urgent task index
int heapPop() {
    int result = heap[0];

    heap[0] = heap[heapSize - 1];
    heapSize--;

    // Move down to the correct place
    int i = 0;

    while (true) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int best = i;

        if (left < heapSize && moreUrgentIndex(heap[left], heap[best]))
            best = left;

        if (right < heapSize && moreUrgentIndex(heap[right], heap[best]))
            best = right;

        if (best == i)
            break;

        swap(heap[i], heap[best]);
        i = best;
    }

    return result;
}

// ---------------- GREEDY DEADLINE SCHEDULING (EDF) ----------------

void edfSchedule() {
    int perDay = readInt("Study hours per day (1-16): ", 1, 16);

    // Put all pending tasks into the heap
    heapSize = 0;

    for (int i = 0; i < taskCount; i++) {
        if (!tasks[i].done)
            heapPush(i);
    }

    if (heapSize == 0) {
        cout << "No pending tasks.\n";
        return;
    }

    int usedHours = 0;   // total hours planned so far
    int late = 0;        // tasks that will miss deadline
    int order = 1;

    cout << "\nGreedy Schedule:\n";

    while (heapSize > 0) {
        Task t = tasks[heapPop()];

        int startDay = usedHours / perDay + 1;
        usedHours = usedHours + t.hours;
        int endDay = (usedHours + perDay - 1) / perDay;   // round up

        bool isLate = endDay > t.deadline;

        if (isLate)
            late++;

        cout << order << ". [" << t.id << "] " << t.title
             << " Day " << startDay << "-" << endDay
             << " Deadline: " << t.deadline;

        if (isLate)
            cout << " WILL MISS DEADLINE\n";
        else
            cout << " OK\n";

        order++;
    }

    if (late == 0)
        cout << "All deadlines can be met.\n";
    else
        cout << late << " task(s) may miss deadline.\n";
}

// ---------------- KNAPSACK DP ----------------

// Value of a task: higher priority and closer deadline = more value
int taskValue(Task t) {
    int extra = 10 - t.deadline;

    if (extra < 0)
        extra = 0;

    return t.priority * 10 + extra;
}

void planToday() {
    int W = readInt("Available hours today (1-16): ", 1, 16);

    // Only pending tasks that can fit in W hours
    int items[MAX];
    int n = 0;

    for (int i = 0; i < taskCount; i++) {
        if (!tasks[i].done && tasks[i].hours <= W) {
            items[n] = i;
            n++;
        }
    }

    if (n == 0) {
        cout << "No task fits today.\n";
        return;
    }

    // dp[i][j] = best value using first i items with j hours
    int dp[MAX + 1][17] = {0};

    for (int i = 1; i <= n; i++) {
        int index = items[i - 1];
        int w = tasks[index].hours;
        int v = taskValue(tasks[index]);

        for (int j = 0; j <= W; j++) {
            // Option 1: skip this task
            dp[i][j] = dp[i - 1][j];

            // Option 2: take this task (if it fits)
            if (j >= w && dp[i - 1][j - w] + v > dp[i][j])
                dp[i][j] = dp[i - 1][j - w] + v;
        }
    }

    // Backtrack to find which tasks were chosen
    int chosen[MAX];
    int chosenCount = 0;
    int j = W;

    for (int i = n; i >= 1; i--) {
        if (dp[i][j] != dp[i - 1][j]) {
            int index = items[i - 1];
            chosen[chosenCount] = index;
            chosenCount++;
            j = j - tasks[index].hours;
        }
    }

    cout << "\nBest plan for today:\n";
    cout << "Maximum value = " << dp[n][W] << "\n";

    int total = 0;

    // chosen[] is in reverse order, so print from the end
    for (int i = chosenCount - 1; i >= 0; i--) {
        Task t = tasks[chosen[i]];

        cout << "[" << t.id << "] " << t.title
             << " Hours: " << t.hours
             << " Priority: " << t.priority
             << " Deadline: " << t.deadline << "\n";

        total = total + t.hours;
    }

    cout << "Total hours used: " << total << "/" << W << "\n";
}

// ---------------- GRAPH DFS ----------------

// Can we go from task 'from' to task 'to' by following dependencies?
bool reaches(int from, int to, bool visited[]) {
    if (from == to)
        return true;

    int index = findIndexById(from);

    if (index == -1)
        return false;

    visited[index] = true;

    for (int i = 0; i < depCount; i++) {
        if (deps[i].pre == from) {
            int next = deps[i].task;
            int nextIndex = findIndexById(next);

            if (nextIndex != -1 && !visited[nextIndex]) {
                if (reaches(next, to, visited))
                    return true;
            }
        }
    }

    return false;
}

// ---------------- ADD DEPENDENCY ----------------

void addDependency() {
    if (depCount == MAX_DEPS) {
        cout << "Dependency limit reached.\n";
        return;
    }

    int pre = readInt("Prerequisite task ID: ", 1, BIG);
    int t = readInt("Dependent task ID: ", 1, BIG);

    if (findIndexById(pre) == -1 || findIndexById(t) == -1) {
        cout << "Invalid task ID.\n";
        return;
    }

    if (pre == t) {
        cout << "A task cannot depend on itself.\n";
        return;
    }

    for (int i = 0; i < depCount; i++) {
        if (deps[i].pre == pre && deps[i].task == t) {
            cout << "Dependency already exists.\n";
            return;
        }
    }

    // If 'pre' is already reachable from 't', a cycle would form
    bool visited[MAX] = {false};

    if (reaches(t, pre, visited)) {
        cout << "Rejected: Circular dependency!\n";
        return;
    }

    deps[depCount].pre = pre;
    deps[depCount].task = t;
    depCount++;

    cout << "Dependency added: " << pre << " -> " << t << "\n";
}

// ---------------- STATISTICS ----------------

void showStats() {
    if (taskCount == 0) {
        cout << "No tasks yet.\n";
        return;
    }

    int done = 0;
    int pendingHours = 0;

    string subjects[MAX];      // list of different subjects
    int completed[MAX] = {0};  // done tasks per subject
    int total[MAX] = {0};      // all tasks per subject
    int subjectCount = 0;

    for (int i = 0; i < taskCount; i++) {
        if (tasks[i].done)
            done++;
        else
            pendingHours = pendingHours + tasks[i].hours;

        // Find this subject in the list
        int index = -1;

        for (int j = 0; j < subjectCount; j++) {
            if (subjects[j] == tasks[i].subject) {
                index = j;
                break;
            }
        }

        // New subject: add it to the list
        if (index == -1) {
            index = subjectCount;
            subjects[index] = tasks[i].subject;
            subjectCount++;
        }

        total[index]++;

        if (tasks[i].done)
            completed[index]++;
    }

    cout << "\nTotal tasks: " << taskCount;
    cout << "\nCompleted: " << done;
    cout << "\nProgress: " << fixed << setprecision(1)
         << 100.0 * done / taskCount << "%";
    cout << "\nPending hours: " << pendingHours;
    cout << "\nProgress by subject:\n";

    for (int i = 0; i < subjectCount; i++)
        cout << subjects[i] << ": " << completed[i] << "/" << total[i] << "\n";
}

// ---------------- SAVE DATA ----------------

void saveData() {
    ofstream out(FILE_NAME);

    if (!out) {
        cout << "Could not save file.\n";
        return;
    }

    out << nextId << "\n";
    out << taskCount << "\n";

    for (int i = 0; i < taskCount; i++) {
        out << tasks[i].id << " "
            << tasks[i].priority << " "
            << tasks[i].deadline << " "
            << tasks[i].hours << " "
            << tasks[i].done << "\n";

        out << tasks[i].title << "\n";
        out << tasks[i].subject << "\n";
    }

    out << depCount << "\n";

    for (int i = 0; i < depCount; i++)
        out << deps[i].pre << " " << deps[i].task << "\n";

    cout << "Data saved successfully.\n";
}

// ---------------- LOAD DATA ----------------

void loadData() {
    ifstream in(FILE_NAME);

    if (!in)
        return;   // no file yet, start fresh

    int n, m;

    if (!(in >> nextId >> n) || n < 0 || n > MAX) {
        cout << "Invalid save file.\n";
        return;
    }

    taskCount = 0;
    depCount = 0;

    for (int i = 0; i < n; i++) {
        Task t;
        int d;

        if (!(in >> t.id >> t.priority >> t.deadline >> t.hours >> d)) {
            taskCount = 0;
            cout << "Could not load task data.\n";
            return;
        }

        in.ignore(1000, '\n');   // skip the rest of the line

        getline(in, t.title);
        getline(in, t.subject);

        if (!in) {
            taskCount = 0;
            cout << "Could not load task text.\n";
            return;
        }

        t.done = (d != 0);

        tasks[taskCount] = t;
        taskCount++;
    }

    if (!(in >> m) || m < 0 || m > MAX_DEPS) {
        cout << "Invalid dependency data.\n";
        return;
    }

    for (int i = 0; i < m; i++) {
        if (!(in >> deps[i].pre >> deps[i].task)) {
            depCount = 0;
            cout << "Could not load dependencies.\n";
            return;
        }

        depCount++;
    }

    cout << "Loaded " << taskCount << " task(s).\n";
}

// ---------------- MENU ----------------

void showMenu() {
    cout << "\n===== SMART STUDY TASK MANAGER =====\n";
    cout << "1. Add task\n";
    cout << "2. View all tasks (Merge Sort)\n";
    cout << "3. Search task (Binary Search)\n";
    cout << "4. Mark task as done\n";
    cout << "5. Delete task\n";
    cout << "6. Deadline schedule (Heap)\n";
    cout << "7. Best plan for today (Knapsack DP)\n";
    cout << "8. Add prerequisite (DFS)\n";
    cout << "9. Statistics\n";
    cout << "10. Save data\n";
    cout << "0. Save and Exit\n";
}

// ---------------- MAIN ----------------

int main() {
    loadData();

    while (true) {
        showMenu();

        int choice = readInt("Choose: ", 0, 10);

        if (choice == 1)       addTask();
        else if (choice == 2)  viewAll();
        else if (choice == 3)  searchTask();
        else if (choice == 4)  markDone();
        else if (choice == 5)  deleteTask();
        else if (choice == 6)  edfSchedule();
        else if (choice == 7)  planToday();
        else if (choice == 8)  addDependency();
        else if (choice == 9)  showStats();
        else if (choice == 10) saveData();
        else {
            saveData();
            cout << "Goodbye!\n";
            return 0;
        }
    }
}
