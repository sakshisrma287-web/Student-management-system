/*
    STUDENT MANAGEMENT SYSTEM
    --------------------------------------------------------
    A console-based Student Management System in C++ that
    manages student records with persistent file storage.

    Features:
        1. Add a new student record
        2. Display all student records
        3. Search for a student by Roll Number
        4. Update an existing student record
        5. Delete a student record
        6. Exit

    Data is stored persistently in a binary file called
    "students.dat" in the same directory as the executable,
    so records survive across program runs.

    Compile:
        g++ -std=c++17 -o student_management_system student_management_system.cpp
    Run:
        ./student_management_system
    --------------------------------------------------------
*/

#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstring>
#include <limits>
#include <vector>

using namespace std;

// ---------------------------------------------------------
// Student record structure
// Fixed-size char arrays are used (instead of std::string)
// so every record occupies the same number of bytes in the
// file. That makes direct, in-place update/delete possible
// via random file access (no need to rewrite the whole file
// for every operation, except delete which rebuilds the file).
// ---------------------------------------------------------
struct Student {
    int  rollNo;
    char name[50];
    int  age;
    char course[30];
    float marks;
};

const char* DATA_FILE = "students.dat";

// ---------------------------------------------------------
// Utility: clear a bad cin state and discard the rest of
// the current input line. Prevents infinite loops when the
// user types letters where a number is expected.
// ---------------------------------------------------------
void clearInputBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// ---------------------------------------------------------
// Utility: safely read an integer from the console
// ---------------------------------------------------------
int readInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        cin >> value;
        if (cin.fail()) {
            clearInputBuffer();
            cout << "Invalid input. Please enter a whole number.\n";
        } else {
            clearInputBuffer();
            return value;
        }
    }
}

// ---------------------------------------------------------
// Utility: safely read a float from the console
// ---------------------------------------------------------
float readFloat(const string& prompt) {
    float value;
    while (true) {
        cout << prompt;
        cin >> value;
        if (cin.fail()) {
            clearInputBuffer();
            cout << "Invalid input. Please enter a number.\n";
        } else {
            clearInputBuffer();
            return value;
        }
    }
}

// ---------------------------------------------------------
// Utility: read a full line of text (allows spaces) into a
// fixed-size char array, truncating if necessary.
// ---------------------------------------------------------
void readLine(const string& prompt, char* dest, size_t size) {
    string temp;
    while (true) {
        cout << prompt;
        getline(cin, temp);
        if (temp.empty()) {
            cout << "This field cannot be empty.\n";
            continue;
        }
        break;
    }
    strncpy(dest, temp.c_str(), size - 1);
    dest[size - 1] = '\0';
}

// ---------------------------------------------------------
// Checks whether a roll number already exists in the file
// ---------------------------------------------------------
bool rollNumberExists(int rollNo) {
    ifstream inFile(DATA_FILE, ios::binary);
    if (!inFile) return false;

    Student s;
    while (inFile.read(reinterpret_cast<char*>(&s), sizeof(Student))) {
        if (s.rollNo == rollNo) {
            inFile.close();
            return true;
        }
    }
    inFile.close();
    return false;
}

// ---------------------------------------------------------
// 1. ADD a new student record
// ---------------------------------------------------------
void addStudent() {
    Student s;
    cout << "\n----- Add New Student -----\n";

    s.rollNo = readInt("Enter Roll Number: ");
    if (rollNumberExists(s.rollNo)) {
        cout << "A student with Roll Number " << s.rollNo
             << " already exists. Use Update instead.\n";
        return;
    }

    readLine("Enter Name: ", s.name, sizeof(s.name));
    s.age = readInt("Enter Age: ");
    readLine("Enter Course: ", s.course, sizeof(s.course));
    s.marks = readFloat("Enter Marks: ");

    ofstream outFile(DATA_FILE, ios::binary | ios::app);
    if (!outFile) {
        cout << "Error: Could not open data file for writing.\n";
        return;
    }
    outFile.write(reinterpret_cast<char*>(&s), sizeof(Student));
    outFile.close();

    cout << "Student record added successfully.\n";
}

// ---------------------------------------------------------
// Helper: print a formatted table header
// ---------------------------------------------------------
void printHeader() {
    cout << left
         << setw(10) << "RollNo"
         << setw(22) << "Name"
         << setw(6)  << "Age"
         << setw(20) << "Course"
         << setw(8)  << "Marks" << '\n';
    cout << string(66, '-') << '\n';
}

// ---------------------------------------------------------
// Helper: print a single student's row
// ---------------------------------------------------------
void printStudent(const Student& s) {
    cout << left
         << setw(10) << s.rollNo
         << setw(22) << s.name
         << setw(6)  << s.age
         << setw(20) << s.course
         << setw(8)  << fixed << setprecision(2) << s.marks << '\n';
}

// ---------------------------------------------------------
// 2. DISPLAY all student records
// ---------------------------------------------------------
void displayAll() {
    ifstream inFile(DATA_FILE, ios::binary);
    if (!inFile) {
        cout << "\nNo records found. Please add a student first.\n";
        return;
    }

    Student s;
    bool any = false;
    cout << "\n----- All Student Records -----\n";

    while (inFile.read(reinterpret_cast<char*>(&s), sizeof(Student))) {
        if (!any) {
            printHeader();
            any = true;
        }
        printStudent(s);
    }
    inFile.close();

    if (!any) {
        cout << "No records found. Please add a student first.\n";
    }
}

// ---------------------------------------------------------
// 3. SEARCH for a student by Roll Number
// Returns true and fills 'result' if found.
// ---------------------------------------------------------
bool findStudent(int rollNo, Student& result) {
    ifstream inFile(DATA_FILE, ios::binary);
    if (!inFile) return false;

    Student s;
    while (inFile.read(reinterpret_cast<char*>(&s), sizeof(Student))) {
        if (s.rollNo == rollNo) {
            result = s;
            inFile.close();
            return true;
        }
    }
    inFile.close();
    return false;
}

void searchStudent() {
    cout << "\n----- Search Student -----\n";
    int rollNo = readInt("Enter Roll Number to search: ");

    Student s;
    if (findStudent(rollNo, s)) {
        printHeader();
        printStudent(s);
    } else {
        cout << "No student found with Roll Number " << rollNo << ".\n";
    }
}

// ---------------------------------------------------------
// 4. UPDATE an existing student record
// Finds the record's byte offset and overwrites it in place.
// ---------------------------------------------------------
void updateStudent() {
    cout << "\n----- Update Student -----\n";
    int rollNo = readInt("Enter Roll Number to update: ");

    fstream file(DATA_FILE, ios::binary | ios::in | ios::out);
    if (!file) {
        cout << "No records found. Please add a student first.\n";
        return;
    }

    Student s;
    long position = -1;
    long recordIndex = 0;

    while (file.read(reinterpret_cast<char*>(&s), sizeof(Student))) {
        if (s.rollNo == rollNo) {
            position = recordIndex * sizeof(Student);
            break;
        }
        recordIndex++;
    }

    if (position == -1) {
        cout << "No student found with Roll Number " << rollNo << ".\n";
        file.close();
        return;
    }

    cout << "Current record:\n";
    printHeader();
    printStudent(s);

    cout << "\nEnter new details (Roll Number cannot be changed):\n";
    readLine("Enter Name: ", s.name, sizeof(s.name));
    s.age = readInt("Enter Age: ");
    readLine("Enter Course: ", s.course, sizeof(s.course));
    s.marks = readFloat("Enter Marks: ");

    file.clear();
    file.seekp(position, ios::beg);
    file.write(reinterpret_cast<char*>(&s), sizeof(Student));
    file.close();

    cout << "Student record updated successfully.\n";
}

// ---------------------------------------------------------
// 5. DELETE a student record
// Rebuilds the file, skipping the record to remove, since
// binary files can't easily shrink in place.
// ---------------------------------------------------------
void deleteStudent() {
    cout << "\n----- Delete Student -----\n";
    int rollNo = readInt("Enter Roll Number to delete: ");

    ifstream inFile(DATA_FILE, ios::binary);
    if (!inFile) {
        cout << "No records found. Please add a student first.\n";
        return;
    }

    vector<Student> records;
    Student s;
    bool found = false;

    while (inFile.read(reinterpret_cast<char*>(&s), sizeof(Student))) {
        if (s.rollNo == rollNo) {
            found = true;
            continue; // skip this record (delete it)
        }
        records.push_back(s);
    }
    inFile.close();

    if (!found) {
        cout << "No student found with Roll Number " << rollNo << ".\n";
        return;
    }

    ofstream outFile(DATA_FILE, ios::binary | ios::trunc);
    for (const auto& rec : records) {
        outFile.write(reinterpret_cast<const char*>(&rec), sizeof(Student));
    }
    outFile.close();

    cout << "Student record deleted successfully.\n";
}

// ---------------------------------------------------------
// Menu display and main program loop
// ---------------------------------------------------------
void showMenu() {
    cout << "\n================ STUDENT MANAGEMENT SYSTEM ================\n";
    cout << "1. Add Student\n";
    cout << "2. Display All Students\n";
    cout << "3. Search Student by Roll Number\n";
    cout << "4. Update Student\n";
    cout << "5. Delete Student\n";
    cout << "6. Exit\n";
    cout << "=============================================================\n";
}

int main() {
    int choice;

    cout << "Welcome to the Student Management System\n";
    cout << "Records are stored persistently in \"" << DATA_FILE << "\"\n";

    do {
        showMenu();
        choice = readInt("Enter your choice (1-6): ");

        switch (choice) {
            case 1: addStudent();     break;
            case 2: displayAll();     break;
            case 3: searchStudent();  break;
            case 4: updateStudent();  break;
            case 5: deleteStudent();  break;
            case 6: cout << "\nExiting... Thank you for using the Student Management System.\n"; break;
            default: cout << "Invalid choice. Please enter a number between 1 and 6.\n";
        }
    } while (choice != 6);

    return 0;
}
