#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>

using namespace std;

string extractValue(string line, string key) {
    size_t start = line.find(key);
    if (start == string::npos) return "";
    start += key.length();
    
    size_t end;
    if (key.back() == '\"') { // If it's a string value
        end = line.find("\"", start);
    } else { // If it's a number (ID)
        end = line.find_first_of(",}", start);
    }
    return line.substr(start, end - start);
}


// --- CLASS 1: TASK (Encapsulation) ---
class Task {
private:
    int id;
    string description;
    string status;
    string createdAt;
    string updatedAt;

public:
    // Constructor to initialize a Task object
    Task(int id, string desc, string stat, string cAt, string uAt) 
        : id(id), description(desc), status(stat), createdAt(cAt), updatedAt(uAt) {}

    // Getters to access private data
    int getId() const { return id; }
    string getStatus() const { return status; }
    string getDescription() const { return description; }

    // Helper to turn Task object into a string for the JSON file
    string toJsonString() const {
        return "{\"id\":" + to_string(id) + 
               ",\"description\":\"" + description + 
               "\",\"status\":\"" + status + 
               "\",\"createdAt\":\"" + createdAt + 
               "\",\"updatedAt\":\"" + updatedAt + "\"}";
    }

    // Helper to print task nicely in the terminal
    void display() const {
        cout << "[" << id << "] " << description << " | Status: " << status << endl;
    }

    void updateDescription(string newDesc, string time) {
        description = newDesc;
        updatedAt = time;
    }
    
    void updateStatus(string newStat, string time) {
        status = newStat;
        updatedAt = time;
    }

};

// --- CLASS 2: TASKMANAGER (Abstraction) ---
class TaskManager {
private:
    string fileName;
    vector<Task> tasks;

    // Internal helper to get time
    string getCurrentTime() {
        time_t now = time(0);
        char buf[80];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
        return string(buf);
    }

public:
    TaskManager(string fName) : fileName(fName) {
        loadFromFile(); // Automatically load tasks when manager starts
    }

    // PHASE 1: Loading from File (Manual Parsing)
    void loadFromFile() {
        tasks.clear();
        ifstream file(fileName);
        if (!file.is_open()) return;
    
        string line;
        while (getline(file, line)) {
            if (line.find("{") != string::npos) {
                try {
                    // Using our helper to pull data out of the text line
                    int id = stoi(extractValue(line, "\"id\":"));
                    string desc = extractValue(line, "\"description\":\"");
                    string stat = extractValue(line, "\"status\":\"");
                    string cAt = extractValue(line, "\"createdAt\":\"");
                    string uAt = extractValue(line, "\"updatedAt\":\"");
    
                    // Reconstruct the Task object
                    tasks.push_back(Task(id, desc, stat, cAt, uAt));
                } catch (...) { continue; }
            }
        }
        file.close();
    }

    void addTask(string desc) {
        // ID logic: If list is empty, ID is 1, otherwise last ID + 1
        int newId = tasks.empty() ? 1 : tasks.back().getId() + 1;
        string now = getCurrentTime();
        
        Task newTask(newId, desc, "todo", now, now);
        tasks.push_back(newTask);
        saveToFile();
        cout << "Task added successfully (ID: " << newId << ")" << endl;
    }

    void listTasks(string filter = "all") {
        if (tasks.empty()) {
            cout << "No tasks found." << endl;
            return;
        }
        for (const auto& t : tasks) {
            if (filter == "all" || t.getStatus() == filter) {
                t.display();
            }
        }
    }

    void saveToFile() {
        ofstream file(fileName);
        file << "[\n";
        for (size_t i = 0; i < tasks.size(); ++i) {
            file << tasks[i].toJsonString() << (i == tasks.size() - 1 ? "" : ",") << "\n";
        }
        file << "]";
        file.close();
    }

    void updateTask(int id, string newDesc) {
        for (auto &t : tasks) {
            if (t.getId() == id) {
                t.updateDescription(newDesc, getCurrentTime());
                saveToFile();
                cout << "Task updated successfully." << endl;
                return;
            }
        }
        cout << "Task ID not found." << endl;
    }
    
    void markStatus(int id, string newStatus) {
        for (auto &t : tasks) {
            if (t.getId() == id) {
                t.updateStatus(newStatus, getCurrentTime());
                saveToFile();
                cout << "Task marked as " << newStatus << " successfully." << endl;
                return;
            }
        }
        cout << "Task ID not found." << endl;
    }

    void deleteTask(int id) {
        bool found = false;
        // We use an iterator to find the specific task
        for (auto it = tasks.begin(); it != tasks.end(); ++it) {
            if (it->getId() == id) {
                tasks.erase(it); // Removes the task from the vector
                found = true;
                break;
            }
        }
    
        if (found) {
            saveToFile(); // Overwrites tasks.json with the updated list
            cout << "Task deleted successfully (ID: " << id << ")" << endl;
        } else {
            cout << "Error: Task ID " << id << " not found." << endl;
        }
    }

};

// --- MAIN FUNCTION (The Controller) ---
int main(int argc, char* argv[]) {
    TaskManager manager("tasks.json");

    if (argc < 2) {
        cout << "Usage: task-cli [add|list|update|delete]" << endl;
        return 1;
    }

    string action = argv[1];

    if (action == "add" && argc > 2) {
        manager.addTask(argv[2]);
    } 
    else if (action == "list") {
        if (argc > 2) {
            manager.listTasks(argv[2]); // Lets you do: ./task_cli list done
        } else {
            manager.listTasks();        // Shows all by default
        }
    } 
    // ... inside main after your current 'add' and 'list' logic ...
    else if (action == "update" && argc > 3) {
        manager.updateTask(stoi(argv[2]), argv[3]);
    }
    else if (action == "mark-in-progress" && argc > 2) {
        manager.markStatus(stoi(argv[2]), "in-progress");
    }
    else if (action == "mark-done" && argc > 2) {
        manager.markStatus(stoi(argv[2]), "done");
    }
    else if (action == "delete" && argc > 2) {
        // stoi converts the ID you typed (string) into a number (int)
        manager.deleteTask(stoi(argv[2]));
    }
    else {
        cout << "Invalid command." << endl;
    }

    return 0;
}