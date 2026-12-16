
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

#define FILE_NAME "students.csv"
#define MAX_NAME 50
#define N 15
#define K 3

typedef struct {
    int id;
    char name[MAX_NAME];
    double attendance;
    double marks;
    double assignments;
    double hours;
} Student;

typedef struct {
    double attendance;
    double marks;
    double assignments;
    double hours;
    int category;
} TrainingData;

/* Synthetic demonstration training data */
TrainingData training[N] = {
    {95, 90, 95, 6, 0},
    {90, 85, 90, 5, 0},
    {88, 92, 100, 7, 0},
    {85, 80, 85, 4, 0},
    {92, 88, 90, 6, 0},

    {75, 65, 70, 3, 1},
    {78, 60, 65, 2, 1},
    {70, 68, 75, 3, 1},
    {80, 70, 60, 4, 1},
    {72, 62, 70, 2, 1},

    {45, 35, 30, 1, 2},
    {50, 40, 35, 1, 2},
    {55, 30, 40, 2, 2},
    {40, 45, 25, 1, 2},
    {60, 38, 30, 1, 2}
};

const char *labels[] = {
    "ON TRACK",
    "NEEDS SUPPORT",
    "HIGH SUPPORT PRIORITY"
};

/* Read a complete line */
void readLine(char *buffer, int size) {
    if (fgets(buffer, size, stdin) == NULL) {
        printf("Input error.\n");
        exit(1);
    }

    buffer[strcspn(buffer, "\n")] = '\0';
}

/* Read and validate integer input */
int readInt(const char *message) {
    char buffer[100], *end;
    long value;

    while (1) {
        printf("%s", message);
        readLine(buffer, sizeof(buffer));

        value = strtol(buffer, &end, 10);

        while (*end == ' ') end++;

        if (end != buffer && *end == '\0' &&
            value >= 0 && value <= 2147483647L) {
            return (int)value;
        }

        printf("Invalid input. Enter a valid number.\n");
    }
}

/* Read and validate decimal input */
double readDouble(const char *message,
                  double min, double max) {
    char buffer[100], *end;
    double value;

    while (1) {
        printf("%s", message);
        readLine(buffer, sizeof(buffer));

        value = strtod(buffer, &end);

        while (*end == ' ') end++;

        if (end != buffer && *end == '\0' &&
            isfinite(value) && value >= min && value <= max) {
            return value;
        }

        printf("Enter a value between %.1f and %.1f.\n",
               min, max);
    }
}

/* Check whether student ID already exists */
int idExists(int id) {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;

    if (fp == NULL)
        return 0;

    while (fscanf(fp,
        "%d,%49[^,],%lf,%lf,%lf,%lf\n",
        &s.id, s.name, &s.attendance,
        &s.marks, &s.assignments, &s.hours) == 6) {

        if (s.id == id) {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Register a student */
void addStudent() {
    Student s;

    printf("\n========== STUDENT REGISTRATION ==========\n");

    while (1) {
        s.id = readInt("Enter Student ID: ");

        if (!idExists(s.id))
            break;

        printf("This ID already exists. Try another.\n");
    }

    do {
        printf("Enter Student Name: ");
        readLine(s.name, sizeof(s.name));

        if (strlen(s.name) == 0 ||
            strchr(s.name, ',') != NULL) {
            printf("Enter a valid name without commas.\n");
        }
    } while (strlen(s.name) == 0 ||
             strchr(s.name, ',') != NULL);

    s.attendance =
        readDouble("Attendance (0-100): ", 0, 100);

    s.marks =
        readDouble("Internal Marks (0-100): ", 0, 100);

    s.assignments =
        readDouble("Assignment Completion (0-100): ", 0, 100);

    s.hours =
        readDouble("Daily Study Hours (0-10): ", 0, 10);

    FILE *fp = fopen(FILE_NAME, "a");

    if (fp == NULL) {
        printf("Unable to open database.\n");
        return;
    }

    fprintf(fp, "%d,%s,%.2f,%.2f,%.2f,%.2f\n",
        s.id, s.name, s.attendance,
        s.marks, s.assignments, s.hours);

    fclose(fp);

    printf("\nStudent registered successfully!\n");
}

/* Display all students */
void viewStudents() {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;
    int found = 0;

    if (fp == NULL) {
        printf("\nNo student records found.\n");
        return;
    }

    printf("\n========== STUDENT RECORDS ==========\n");

    printf("%-8s %-20s %-12s %-10s\n",
           "ID", "NAME", "ATTENDANCE", "MARKS");

    while (fscanf(fp,
        "%d,%49[^,],%lf,%lf,%lf,%lf\n",
        &s.id, s.name, &s.attendance,
        &s.marks, &s.assignments, &s.hours) == 6) {

        printf("%-8d %-20s %-12.1f %-10.1f\n",
               s.id, s.name, s.attendance, s.marks);

        found = 1;
    }

    if (!found)
        printf("No student records found.\n");

    fclose(fp);
}

/* Calculate normalized Euclidean distance */
double calculateDistance(Student s, TrainingData t) {
    return sqrt(
        pow((s.attendance - t.attendance) / 100.0, 2) +
        pow((s.marks - t.marks) / 100.0, 2) +
        pow((s.assignments - t.assignments) / 100.0, 2) +
        pow((s.hours - t.hours) / 10.0, 2)
    );
}

/* KNN prediction */
int predictCategory(Student s) {
    double nearestDistance[K];
    int nearestCategory[K];

    for (int i = 0; i < K; i++) {
        nearestDistance[i] = DBL_MAX;
        nearestCategory[i] = -1;
    }

    for (int i = 0; i < N; i++) {
        double d = calculateDistance(s, training[i]);

        for (int j = 0; j < K; j++) {
            if (d < nearestDistance[j]) {

                for (int m = K - 1; m > j; m--) {
                    nearestDistance[m] = nearestDistance[m - 1];
                    nearestCategory[m] = nearestCategory[m - 1];
                }

                nearestDistance[j] = d;
                nearestCategory[j] = training[i].category;
                break;
            }
        }
    }

    int votes[3] = {0, 0, 0};

    for (int i = 0; i < K; i++)
        votes[nearestCategory[i]]++;

    int result = 0;

    for (int i = 1; i < 3; i++) {
        if (votes[i] > votes[result])
            result = i;
    }

    return result;
}

/* Generate prediction report */
void analyzeStudent() {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;
    int id, found = 0;

    if (fp == NULL) {
        printf("\nNo student database available.\n");
        return;
    }

    id = readInt("\nEnter Student ID to analyse: ");

    while (fscanf(fp,
        "%d,%49[^,],%lf,%lf,%lf,%lf\n",
        &s.id, s.name, &s.attendance,
        &s.marks, &s.assignments, &s.hours) == 6) {

        if (s.id == id) {
            found = 1;
            break;
        }
    }

    fclose(fp);

    if (!found) {
        printf("Student not found.\n");
        return;
    }

    int result = predictCategory(s);

    printf("\n========== ACADEMIC ANALYSIS ==========\n");
    printf("Student Name: %s\n", s.name);
    printf("Student ID: %d\n", s.id);

    printf("Attendance: %.2f%%\n", s.attendance);
    printf("Internal Marks: %.2f\n", s.marks);
    printf("Assignments: %.2f%%\n", s.assignments);
    printf("Study Hours: %.2f\n", s.hours);

    printf("\nKNN Prediction: %s\n", labels[result]);

    printf("\nImprovement Suggestions:\n");

    if (s.attendance < 75)
        printf("- Work towards improving attendance.\n");

    if (s.marks < 60)
        printf("- Practise subjects and revise regularly.\n");

    if (s.assignments < 70)
        printf("- Complete pending assignments.\n");

    if (s.hours < 3)
        printf("- Follow a regular study schedule.\n");

    if (s.attendance >= 75 && s.marks >= 60 &&
        s.assignments >= 70 && s.hours >= 3)
        printf("- Maintain your current study routine.\n");

    printf("\nNote: Demonstration model, not a validated "
           "academic assessment.\n");
}

/* Main menu */
int main() {
    int choice;

    while (1) {
        printf("\n");
        printf("==========================================\n");
        printf("       SMART ACADEMIC RISK PREDICTOR\n");
        printf("==========================================\n");

        printf("1. Register Student\n");
        printf("2. View All Students\n");
        printf("3. Analyse Student Performance\n");
        printf("4. Exit\n");

        printf("==========================================\n");

        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1:
                addStudent();
                break;

            case 2:
                viewStudents();
                break;

            case 3:
                analyzeStudent();
                break;

            case 4:
                printf("\nThank you for using the system!\n");
                return 0;

            default:
                printf("\nInvalid choice. Try again.\n");
        }
    }
}
