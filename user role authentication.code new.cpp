#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#include <iomanip>

using namespace std;


struct User {
    string username;
    string password; 
    string role;    
};


struct Session {
    bool active = false;
    chrono::system_clock::time_point lastActivity;
    User* user = nullptr;
};


string hashPassword(const string& password) {
    unsigned long hash = 5381;
    for (char c : password) {
        hash = ((hash << 5) + hash) + c; 
    }
    stringstream ss;
    ss << hex << hash;
    return ss.str();
}


void logAction(const string& action, const string& username = "Unknown") {
    ofstream file("audit.log", ios::app);
    if (!file.is_open()) {
        cout << "Error: Unable to open audit log.\n";
        return;
    }
    auto now = chrono::system_clock::now();
    auto time = chrono::system_clock::to_time_t(now);
    file << ctime(&time)<<" | User: "<<username<<" | Action: "<< action<<"\n";
    file.close();
}


bool isValidInput(const string& input) {
    if (input.empty()) {
        cout << "Error: Input cannot be empty.\n";
        return false;
    }
    if (input.find(',') != string::npos) {
        cout << "Error: Input cannot contain commas.\n";
        return false;
    }
    return true;
}


bool userExists(const string& username, const vector<User>& users) {
    for (const auto& user : users) {
        if (user.username == username) {
            return true;
        }
    }
    return false;
}


vector<User> loadUsers() {
    vector<User> users;
    ifstream file("users.txt");
    if (!file.is_open()) {
        logAction("Failed to open users.txt for reading");
        return users;
    }
    string line;
    while (getline(file, line)) {
        stringstream ss(line);
        string username, password, role;
        getline(ss, username, ',');
        getline(ss, password, ',');
        getline(ss, role, ',');
        users.push_back({username, password, role});
    }
    file.close();
    logAction("Loaded users from file");
    return users;
}


void saveUsers(const vector<User>& users) {
    ofstream file("users.txt");
    if (!file.is_open()) {
        cout << "Error: Unable to open file for writing.\n";
        logAction("Failed to open users.txt for writing");
        return;
    }
    for (const auto& user : users) {
        file << user.username << "," << user.password << "," << user.role << "\n";
    }
    file.close();
    logAction("Saved users to file");
}


void registerUser(vector<User>& users) {
    string username, password, role;
    cout << "\n--- User Registration ---\n";
    cout << "Enter username: ";
    cin >> username;
    if (!isValidInput(username) || userExists(username, users)) {
        cout << "Error: Invalid or existing username.\n";
        logAction("Failed registration attempt: Invalid/existing username", username);
        return;
    }

    cout << "Enter password: ";
    cin >> password;
    if (!isValidInput(password)) {
        logAction("Failed registration attempt: Invalid password", username);
        return;
    }

    cout << "Enter role (Admin/User/Guest): ";
    cin >> role;
    if (role != "Admin" && role != "User" && role != "Guest") {
        cout << "Error: Invalid role. Choose Admin, User, or Guest.\n";
        logAction("Failed registration attempt: Invalid role", username);
        return;
    }

    User newUser = {username, hashPassword(password), role};
    users.push_back(newUser);
    saveUsers(users);
    cout << "User registered successfully!\n";
    logAction("User registered", username);
}


User* login(vector<User>& users, Session& session) {
    string username, password;
    cout << "\n--- User Login ---\n";
    cout << "Enter username: ";
    cin >> username;
    cout << "Enter password: ";
    cin >> password;

    for (auto& user : users) {
        if (user.username == username && user.password == hashPassword(password)) {
            cout << "Login successful! Welcome, " << user.username << " (" << user.role << ").\n";
            session.active = true;
            session.user = &user;
            session.lastActivity = chrono::system_clock::now();
            logAction("Successful login", username);
            return &user;
        }
    }
    cout << "Error: Invalid username or password.\n";
    logAction("Failed login attempt", username);
    return nullptr;
}


bool isSessionActive(Session& session) {
    if (!session.active) return false;
    auto now = chrono::system_clock::now();
    auto duration = chrono::duration_cast<chrono::seconds>(now - session.lastActivity).count();
    if (duration > 300) { // 5 minutes
        cout << "Session timed out. Please log in again.\n";
        logAction("Session timeout", session.user ? session.user->username : "Unknown");
        session.active = false;
        session.user = nullptr;
        return false;
    }
    return true;
}


void viewAllUsers(const vector<User>& users, const string& adminUsername) {
    cout << "\n--- All Users ---\n";
    if (users.empty()) {
        cout << "No users found.\n";
        return;
    }
    cout << left << setw(20) << "Username" << setw(10) << "Role" << "\n";
    cout << string(30, '-') << "\n";
    for (const auto& user : users) {
        cout << left << setw(20) << user.username << setw(10) << user.role << "\n";
    }
    logAction("Viewed all users", adminUsername);
}


void viewProfile(const User& user) {
    cout << "\n--- User Profile ---\n";
    cout << "Username: " << user.username << "\n";
    cout << "Role: " << user.role << "\n";
    logAction("Viewed profile", user.username);
}


void updatePassword(vector<User>& users, User& currentUser) {
    string newPassword;
    cout << "\n--- Update Password ---\n";
    cout << "Enter new password: ";
    cin >> newPassword;
    if (!isValidInput(newPassword)) {
        logAction("Failed password update: Invalid password", currentUser.username);
        return;
    }

    for (auto& user : users) {
        if (user.username == currentUser.username) {
            user.password = hashPassword(newPassword);
            currentUser.password = user.password;
            break;
        }
    }
    saveUsers(users);
    cout << "Password updated successfully!\n";
    logAction("Password updated", currentUser.username);
}


void assignRole(vector<User>& users, const string& adminUsername) {
    string username, newRole;
    cout << "\n--- Assign Role ---\n";
    cout << "Enter username to assign role: ";
    cin >> username;
    cout << "Enter new role (Admin/User/Guest): ";
    cin >> newRole;

    if (newRole != "Admin" && newRole != "User" && newRole != "Guest") {
        cout << "Error: Invalid role.\n";
        logAction("Failed role assignment: Invalid role", adminUsername);
        return;
    }

    for (auto& user : users) {
        if (user.username == username) {
            user.role = newRole;
            saveUsers(users);
            cout << "Role updated successfully for " << username << "!\n";
            logAction("Assigned role " + newRole + " to " + username, adminUsername);
            return;
        }
    }
    cout << "Error: Username not found.\n";
    logAction("Failed role assignment: Username not found", adminUsername);
}


void guestMenu(Session& session) {
    cout << "\n--- Guest Menu ---\n";
    cout << "1. View Public Information\n";
    cout << "2. Exit\n";
    int choice;
    cout << "Enter choice: ";
    cin >> choice;
    if (!isSessionActive(session)) return;
    session.lastActivity = chrono::system_clock::now();
    if (choice == 1) {
        cout << "Public Information: This is a User Role Authentication System.\n";
        logAction("Viewed public info", session.user->username);
    }
}


void userMenu(vector<User>& users, Session& session) {
    while (isSessionActive(session)) {
        cout << "\n--- User Menu ---\n";
        cout << "1. View Profile\n";
        cout << "2. Update Password\n";
        cout << "3. Logout\n";
        int choice;
        cout << "Enter choice: ";
        cin >> choice;
        if (!isSessionActive(session)) return;
        session.lastActivity = chrono::system_clock::now();
        switch (choice) {
            case 1:
                viewProfile(*session.user);
                break;
            case 2:
                updatePassword(users, *session.user);
                break;
            case 3:
                cout << "Logging out...\n";
                logAction("Logged out", session.user->username);
                session.active = false;
                session.user = nullptr;
                return;
            default:
                cout << "Invalid choice.\n";
        }
    }
}


void adminMenu(vector<User>& users, Session& session) {
    while (isSessionActive(session)) {
        cout << "\n--- Admin Menu ---\n";
        cout << "1. View All Users\n";
        cout << "2. Assign Role\n";
        cout << "3. View Profile\n";
        cout << "4. Update Password\n";
        cout << "5. Logout\n";
        int choice;
        cout << "Enter choice: ";
        cin >> choice;
        if (!isSessionActive(session)) return;
        session.lastActivity = chrono::system_clock::now();
        switch (choice) {
            case 1:
                viewAllUsers(users, session.user->username);
                break;
            case 2:
                assignRole(users, session.user->username);
                break;
            case 3:
                viewProfile(*session.user);
                break;
            case 4:
                updatePassword(users, *session.user);
                break;
            case 5:
                cout << "Logging out...\n";
                logAction("Logged out", session.user->username);
                session.active = false;
                session.user = nullptr;
                return;
            default:
                cout << "Invalid choice.\n";
        }
    }
}


int main() {
    vector<User> users = loadUsers();
    Session session;
    while (true) {
        cout << "\n--- User Role Authentication System ---\n";
        cout << "1. Register\n";
        cout << "2. Login\n";
        cout << "3. Exit\n";
        int choice;
        cout << "Enter choice: ";
        cin >> choice;

        switch (choice) {
            case 1:
                registerUser(users);
                break;
            case 2: {
                if (session.active) {
                    cout << "Already logged in. Please log out first.\n";
                    break;
                }
                User* loggedInUser = login(users, session);
                if (loggedInUser) {
                    if (loggedInUser->role == "Admin") {
                        adminMenu(users, session);
                    } else if (loggedInUser->role == "User") {
                        userMenu(users, session);
                    } else if (loggedInUser->role == "Guest") {
                        guestMenu(session);
                    }
                }
                break;
            }
            case 3:
                cout << "Exiting system...\n";
                logAction("System exited");
                return 0;
            default:
                cout << "Invalid choice.\n";
        }
    }
    return 0;
}
