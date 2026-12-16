
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

#define FILE_NAME "students.csv"
#define TEMP_FILE "students.tmp"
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
    double attendance, marks, assignments, hours;
    int category;
} TrainingData;

/* Demonstration training dataset */
TrainingData training[N] = {
    {95,90,95,6,0}, {90,85,90,5,0},
    {88,92,100,7,0}, {85,80,85,4,0},
    {92,88,90,6,0},

    {75,65,70,3,1}, {78,60,65,2,1},
    {70,68,75,3,1}, {80,70,60,4,1},
    {72,62,70,2,1},

    {45,35,30,1,2}, {50,40,35,1,2},
    {55,30,40,2,2}, {40,45,25,1,2},
    {60,38,30,1,2}
};

const char *labels[] = {
    "ON TRACK",
    "NEEDS SUPPORT",
    "HIGH SUPPORT PRIORITY"
};

/* Input functions */

void readLine(char *buffer, int size) {
    if (fgets(buffer, size, stdin) == NULL) {
        printf("Input error.\n");
        exit(1);
    }

    buffer[strcspn(buffer, "\n")] = '\0';
}

int readInt(const char *message) {
    char buffer[100], *end;
    long value;

    while (1) {
        printf("%s", message);
        readLine(buffer, sizeof(buffer));

        value = strtol(buffer, &end, 10);

        while (*end == ' ') end++;

        if (end != buffer && *end == '\0' &&
            value >= 0 && value <= 2147483647L)
            return (int)value;

        printf("Invalid number. Try again.\n");
    }
}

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
            isfinite(value) && value >= min && value <= max)
            return value;

        printf("Enter a value between %.1f and %.1f.\n",
               min, max);
    }
}

void readName(char *name) {
    do {
        printf("Enter Student Name: ");
        readLine(name, MAX_NAME);

        if (strlen(name) == 0 || strchr(name, ',') != NULL)
            printf("Enter a valid name without commas.\n");

    } while (strlen(name) == 0 || strchr(name, ',') != NULL);
}

void inputAcademicDetails(Student *s) {
    s->attendance =
        readDouble("Attendance (0-100): ", 0, 100);

    s->marks =
        readDouble("Internal Marks (0-100): ", 0, 100);

    s->assignments =
        readDouble("Assignment Completion (0-100): ", 0, 100);

    s->hours =
        readDouble("Daily Study Hours (0-10): ", 0, 10);
}

/* Database functions */

int readStudent(FILE *fp, Student *s) {
    return fscanf(fp,
        "%d,%49[^,],%lf,%lf,%lf,%lf\n",
        &s->id, s->name, &s->attendance,
        &s->marks, &s->assignments, &s->hours) == 6;
}

void saveStudent(FILE *fp, Student s) {
    fprintf(fp, "%d,%s,%.2f,%.2f,%.2f,%.2f\n",
        s.id, s.name, s.attendance,
        s.marks, s.assignments, s.hours);
}

int idExists(int id) {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;

    if (!fp) return 0;

    while (readStudent(fp, &s)) {
        if (s.id == id) {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

int findStudent(int id, Student *result) {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;

    if (!fp) return 0;

    while (readStudent(fp, &s)) {
        if (s.id == id) {
            *result = s;
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

void displayStudent(Student s) {
    printf("\n========== STUDENT DETAILS ==========\n");
    printf("ID: %d\n", s.id);
    printf("Name: %s\n", s.name);
    printf("Attendance: %.2f%%\n", s.attendance);
    printf("Internal Marks: %.2f\n", s.marks);
    printf("Assignments: %.2f%%\n", s.assignments);
    printf("Study Hours: %.2f\n", s.hours);
}

/* Feature 1: Register student */

void addStudent() {
    Student s;

    printf("\n========== REGISTER STUDENT ==========\n");

    while (1) {
        s.id = readInt("Enter Student ID: ");

        if (!idExists(s.id)) break;

        printf("ID already exists. Try another.\n");
    }

    readName(s.name);
    inputAcademicDetails(&s);

    FILE *fp = fopen(FILE_NAME, "a");

    if (!fp) {
        printf("Database error.\n");
        return;
    }

    saveStudent(fp, s);
    fclose(fp);

    printf("\nStudent registered successfully!\n");
}

/* Feature 2: View students */

void viewStudents() {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;
    int found = 0;

    if (!fp) {
        printf("\nNo student records found.\n");
        return;
    }

    printf("\n========== ALL STUDENTS ==========\n");
    printf("%-8s %-20s %-12s %-10s\n",
           "ID", "NAME", "ATTENDANCE", "MARKS");

    while (readStudent(fp, &s)) {
        printf("%-8d %-20s %-12.1f %-10.1f\n",
            s.id, s.name, s.attendance, s.marks);
        found = 1;
    }

    if (!found)
        printf("No student records found.\n");

    fclose(fp);
}

/* Feature 3: KNN prediction */

double calculateDistance(Student s, TrainingData t) {
    return sqrt(
        pow((s.attendance - t.attendance) / 100.0, 2) +
        pow((s.marks - t.marks) / 100.0, 2) +
        pow((s.assignments - t.assignments) / 100.0, 2) +
        pow((s.hours - t.hours) / 10.0, 2)
    );
}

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

    for (int i = 1; i < 3; i++)
        if (votes[i] > votes[result])
            result = i;

    return result;
}

// Version 3.0: Predict one training record
// while excluding it from the training data.
int predictCategoryExcluding(int testIndex) {
    Student test = {0};

    test.attendance = training[testIndex].attendance;
    test.marks = training[testIndex].marks;
    test.assignments = training[testIndex].assignments;
    test.hours = training[testIndex].hours;

    double nearestDistance[K];
    int nearestCategory[K];

    for (int i = 0; i < K; i++) {
        nearestDistance[i] = DBL_MAX;
        nearestCategory[i] = -1;
    }

    for (int i = 0; i < N; i++) {
        // Do not compare the test record with itself.
        if (i == testIndex)
            continue;

        double d = calculateDistance(test, training[i]);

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

    for (int i = 0; i < K; i++) {
        if (nearestCategory[i] >= 0 &&
            nearestCategory[i] < 3) {
            votes[nearestCategory[i]]++;
        }
    }

    int result = 0;

    for (int i = 1; i < 3; i++) {
        if (votes[i] > votes[result])
            result = i;
    }

    return result;
}


// Version 3.0: Evaluate model performance
void evaluateModel(void) {
    int confusion[3][3] = {{0}};
    int correct = 0;
    int total = 0;

    const char *categoryNames[3] = {
        "ON TRACK",
        "NEEDS SUPPORT",
        "HIGH SUPPORT PRIORITY"
    };

    printf("\n========== AI MODEL EVALUATION ==========\n");

    if (N < 2 || K < 1 || K >= N) {
        printf("Not enough training records for evaluation.\n");
        return;
    }

    for (int i = 0; i < N; i++) {
        int actual = training[i].category;

        if (actual < 0 || actual >= 3)
            continue;

        int predicted = predictCategoryExcluding(i);

        confusion[actual][predicted]++;
        total++;

        if (actual == predicted)
            correct++;
    }

    if (total == 0) {
        printf("No valid records available for evaluation.\n");
        return;
    }

    double accuracy = (double)correct / total * 100.0;

    printf("\nTotal tested records: %d\n", total);
    printf("Correct predictions: %d\n", correct);
    printf("Incorrect predictions: %d\n", total - correct);
    printf("Model Accuracy: %.2f%%\n", accuracy);

    printf("\n========== CONFUSION MATRIX ==========\n");
    printf("Rows = Actual, Columns = Predicted\n\n");

    printf("%-25s %8s %8s %8s\n",
           "ACTUAL", "ON TRACK", "NEEDS", "HIGH");

    for (int i = 0; i < 3; i++) {
        printf("%-25s", categoryNames[i]);

        for (int j = 0; j < 3; j++) {
            printf("%8d", confusion[i][j]);
        }

        printf("\n");
    }

    printf("\n========== CLASS METRICS ==========\n");

    double macroPrecision = 0.0;
    double macroRecall = 0.0;
    double macroF1 = 0.0;

    for (int i = 0; i < 3; i++) {
        int truePositive = confusion[i][i];
        int falsePositive = 0;
        int falseNegative = 0;

        for (int j = 0; j < 3; j++) {
            if (j != i) {
                falsePositive += confusion[j][i];
                falseNegative += confusion[i][j];
            }
        }

        double precision = 0.0;
        double recall = 0.0;
        double f1 = 0.0;

        if (truePositive + falsePositive > 0) {
            precision = (double)truePositive /
                        (truePositive + falsePositive);
        }

        if (truePositive + falseNegative > 0) {
            recall = (double)truePositive /
                     (truePositive + falseNegative);
        }

        if (precision + recall > 0) {
            f1 = 2.0 * precision * recall /
                 (precision + recall);
        }

        macroPrecision += precision;
        macroRecall += recall;
        macroF1 += f1;

        printf("\n%s\n", categoryNames[i]);
        printf("Precision: %.2f%%\n", precision * 100.0);
        printf("Recall:    %.2f%%\n", recall * 100.0);
        printf("F1-score:  %.2f%%\n", f1 * 100.0);
    }

    printf("\n========== MACRO AVERAGE ==========\n");
    printf("Precision: %.2f%%\n", macroPrecision / 3 * 100.0);
    printf("Recall:    %.2f%%\n", macroRecall / 3 * 100.0);
    printf("F1-score:  %.2f%%\n", macroF1 / 3 * 100.0);

    printf("\n========================================\n");
}


/* Feature 4: Analyse student */

void analyzeStudent() {
    int id = readInt("\nEnter Student ID: ");
    Student s;

    if (!findStudent(id, &s)) {
        printf("Student not found.\n");
        return;
    }

    displayStudent(s);

    int result = predictCategory(s);

    printf("\nKNN Prediction: %s\n", labels[result]);
    printf("\nImprovement Suggestions:\n");

    if (s.attendance < 75)
        printf("- Work towards improving attendance.\n");

    if (s.marks < 60)
        printf("- Revise subjects regularly.\n");

    if (s.assignments < 70)
        printf("- Complete pending assignments.\n");

    if (s.hours < 3)
        printf("- Follow a regular study schedule.\n");

    if (s.attendance >= 75 && s.marks >= 60 &&
        s.assignments >= 70 && s.hours >= 3)
        printf("- Maintain your current study routine.\n");

    printf("\nNote: Educational demonstration model.\n");
}

/* Feature 5: Search student */

void searchStudent() {
    int id = readInt("\nEnter Student ID to search: ");
    Student s;

    if (findStudent(id, &s)) {
        printf("\nStudent found!\n");
        displayStudent(s);
    } else {
        printf("\nStudent not found.\n");
    }
}

/* Replace database using temporary file */

int replaceDatabase() {
    if (remove(FILE_NAME) != 0) {
        printf("Could not replace database file.\n");
        return 0;
    }

    if (rename(TEMP_FILE, FILE_NAME) != 0) {
        printf("Could not rename temporary database.\n");
        return 0;
    }

    return 1;
}

/* Feature 6: Update student */

void updateStudent() {
    int id = readInt("\nEnter Student ID to update: ");

    FILE *fp = fopen(FILE_NAME, "r");
    FILE *temp = fopen(TEMP_FILE, "w");

    if (!fp || !temp) {
        if (fp) fclose(fp);
        if (temp) fclose(temp);
        printf("Database could not be opened.\n");
        return;
    }

    Student s;
    int found = 0;

    while (readStudent(fp, &s)) {
        if (s.id == id) {
            found = 1;

            printf("\nCurrent student information:\n");
            displayStudent(s);

            printf("\nEnter updated information:\n");
            readName(s.name);
            inputAcademicDetails(&s);
        }

        saveStudent(temp, s);
    }

    fclose(fp);
    fclose(temp);

    if (!found) {
        remove(TEMP_FILE);
        printf("Student not found.\n");
        return;
    }

    if (replaceDatabase())
        printf("\nStudent updated successfully!\n");
}

/* Feature 7: Delete student */

void deleteStudent() {
    int id = readInt("\nEnter Student ID to delete: ");

    FILE *fp = fopen(FILE_NAME, "r");
    FILE *temp = fopen(TEMP_FILE, "w");

    if (!fp || !temp) {
        if (fp) fclose(fp);
        if (temp) fclose(temp);
        printf("Database could not be opened.\n");
        return;
    }

    Student s;
    int found = 0;

    while (readStudent(fp, &s)) {
        if (s.id == id) {
            found = 1;
            continue;
        }

        saveStudent(temp, s);
    }

    fclose(fp);
    fclose(temp);

    if (!found) {
        remove(TEMP_FILE);
        printf("Student not found.\n");
        return;
    }

    if (replaceDatabase())
        printf("\nStudent deleted successfully!\n");
}

/* Feature 8: Academic statistics */

void showStatistics() {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;

    if (!fp) {
        printf("\nNo student records available.\n");
        return;
    }

    int total = 0;
    int categoryCount[3] = {0, 0, 0};
    double totalMarks = 0;
    double totalAttendance = 0;

    while (readStudent(fp, &s)) {
        int category = predictCategory(s);

        total++;
        categoryCount[category]++;
        totalMarks += s.marks;
        totalAttendance += s.attendance;
    }

    fclose(fp);

    if (total == 0) {
        printf("\nNo student records available.\n");
        return;
    }

    printf("\n========== ACADEMIC STATISTICS ==========\n");
    printf("Total Students: %d\n", total);
    printf("Average Marks: %.2f\n", totalMarks / total);
    printf("Average Attendance: %.2f%%\n",
           totalAttendance / total);

    printf("\nPrediction Categories:\n");

    for (int i = 0; i < 3; i++) {
        printf("%s: %d\n", labels[i], categoryCount[i]);
    }
}

/* Main menu */

int main() {
    int choice;

    while (1) {
        printf("\n==========================================\n");
        printf("       SMART ACADEMIC RISK PREDICTOR\n");
        printf("==========================================\n");

        printf("1. Register Student\n");
        printf("2. View All Students\n");
        printf("3. Analyse Student Performance\n");
        printf("4. Search Student\n");
        printf("5. Update Student\n");
        printf("6. Delete Student\n");
        printf("7. Academic Statistics\n");
        printf("8. Exit\n");
        printf("9. AI Model Evaluation\n");

        printf("==========================================\n");

        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1: addStudent(); break;
            case 2: viewStudents(); break;
            case 3: analyzeStudent(); break;
            case 4: searchStudent(); break;
            case 5: updateStudent(); break;
            case 6: deleteStudent(); break;
            case 7: showStatistics(); break;
            case 8: printf("\nThank you for using the system!\n");
            return 0;
            case 9: evaluateModel();
            break;
            

            default:
                printf("\nInvalid choice. Try again.\n");
        }
    }
}
