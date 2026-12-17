#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <ctype.h>

#define FILE_NAME "students.csv"
#define TEMP_FILE "students.tmp"
#define MAX_NAME 50
#define MAX_K 7
#define CLASS_COUNT 3
#define FIT_PER_CLASS 24
#define VALIDATION_PER_CLASS 8
#define TEST_PER_CLASS 8
#define FIT_SIZE (CLASS_COUNT * FIT_PER_CLASS)
#define VALIDATION_SIZE (CLASS_COUNT * VALIDATION_PER_CLASS)
#define TRAIN_SIZE (FIT_SIZE + VALIDATION_SIZE)
#define TEST_SIZE (CLASS_COUNT * TEST_PER_CLASS)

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

static TrainingData fitData[FIT_SIZE];
static TrainingData validationData[VALIDATION_SIZE];
static TrainingData training[TRAIN_SIZE];
static TrainingData testing[TEST_SIZE];
static int selectedK = 3;

/* Relative importance of the four normalized input features. */
static const double featureWeights[4] = {1.2, 1.5, 1.0, 0.8};
static const int candidateK[] = {1, 3, 5, 7};

const char *labels[CLASS_COUNT] = {
    "ON TRACK", "NEEDS SUPPORT", "HIGH SUPPORT PRIORITY"
};

/* Create repeatable artificial data. This is demonstration data, not real student data. */
static TrainingData makeSyntheticRecord(int category, int index) {
    static const double baseAttendance[CLASS_COUNT] = {88.0, 72.0, 53.0};
    static const double baseMarks[CLASS_COUNT] = {84.0, 64.0, 42.0};
    static const double baseAssignments[CLASS_COUNT] = {88.0, 68.0, 43.0};
    static const double baseHours[CLASS_COUNT] = {5.5, 3.4, 1.8};

    /* Different modular offsets create variation and some overlap between groups. */
    double a = (double)((index * 7 + category * 3) % 17) - 8.0;
    double m = (double)((index * 5 + category * 4) % 19) - 9.0;
    double w = (double)((index * 9 + category * 2) % 21) - 10.0;
    double h = (double)((index * 3 + category) % 9) - 4.0;

    TrainingData record;
    record.attendance = baseAttendance[category] + a;
    record.marks = baseMarks[category] + m;
    record.assignments = baseAssignments[category] + w;
    record.hours = baseHours[category] + h * 0.35;
    record.category = category;

    if (record.attendance < 0) record.attendance = 0;
    if (record.attendance > 100) record.attendance = 100;
    if (record.marks < 0) record.marks = 0;
    if (record.marks > 100) record.marks = 100;
    if (record.assignments < 0) record.assignments = 0;
    if (record.assignments > 100) record.assignments = 100;
    if (record.hours < 0) record.hours = 0;
    if (record.hours > 10) record.hours = 10;
    return record;
}

static void initializeDataset(void) {
    int fitPosition = 0;
    int validationPosition = 0;
    int trainPosition = 0;
    int testPosition = 0;

    for (int category = 0; category < CLASS_COUNT; category++) {
        for (int i = 0; i < FIT_PER_CLASS; i++) {
            TrainingData record = makeSyntheticRecord(category, i);
            fitData[fitPosition++] = record;
            training[trainPosition++] = record;
        }
        for (int i = FIT_PER_CLASS; i < FIT_PER_CLASS + VALIDATION_PER_CLASS; i++) {
            TrainingData record = makeSyntheticRecord(category, i);
            validationData[validationPosition++] = record;
            training[trainPosition++] = record;
        }
        for (int i = FIT_PER_CLASS + VALIDATION_PER_CLASS;
             i < FIT_PER_CLASS + VALIDATION_PER_CLASS + TEST_PER_CLASS; i++) {
            testing[testPosition++] = makeSyntheticRecord(category, i);
        }
    }
}

/* ---------- Input helpers ---------- */
static void readLine(char *buffer, int size) {
    if (fgets(buffer, size, stdin) == NULL) {
        printf("Input error. Exiting.\n");
        exit(EXIT_FAILURE);
    }
    size_t length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
}

static int readInt(const char *message) {
    char buffer[100];
    while (1) {
        char *end;
        printf("%s", message);
        readLine(buffer, sizeof(buffer));
        long value = strtol(buffer, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (end != buffer && *end == '\0' && value >= 0 && value <= 2147483647L)
            return (int)value;
        printf("Invalid number. Please try again.\n");
    }
}

static double readDouble(const char *message, double min, double max) {
    char buffer[100];
    while (1) {
        char *end;
        printf("%s", message);
        readLine(buffer, sizeof(buffer));
        double value = strtod(buffer, &end);
        while (isspace((unsigned char)*end)) end++;
        if (end != buffer && *end == '\0' && isfinite(value) && value >= min && value <= max)
            return value;
        printf("Enter a valid value between %.1f and %.1f.\n", min, max);
    }
}

static void readName(char *name) {
    while (1) {
        printf("Enter Student Name: ");
        readLine(name, MAX_NAME);
        if (name[0] != '\0' && strchr(name, ',') == NULL) return;
        printf("Name cannot be empty or contain a comma. Try again.\n");
    }
}

static void inputAcademicDetails(Student *s) {
    s->attendance = readDouble("Attendance (0-100): ", 0, 100);
    s->marks = readDouble("Internal Marks (0-100): ", 0, 100);
    s->assignments = readDouble("Assignment Completion (0-100): ", 0, 100);
    s->hours = readDouble("Daily Study Hours (0-10): ", 0, 10);
}

/* ---------- CSV database helpers ---------- */
static int readStudent(FILE *fp, Student *s) {
    return fscanf(fp, "%d,%49[^,],%lf,%lf,%lf,%lf\n",
                  &s->id, s->name, &s->attendance,
                  &s->marks, &s->assignments, &s->hours) == 6;
}

static void saveStudent(FILE *fp, const Student *s) {
    fprintf(fp, "%d,%s,%.2f,%.2f,%.2f,%.2f\n",
            s->id, s->name, s->attendance,
            s->marks, s->assignments, s->hours);
}

static int idExists(int id) {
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

static int findStudent(int id, Student *result) {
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

static void displayStudent(const Student *s) {
    printf("\n========== STUDENT DETAILS ==========\n");
    printf("ID: %d\nName: %s\n", s->id, s->name);
    printf("Attendance: %.2f%%\nInternal Marks: %.2f\n", s->attendance, s->marks);
    printf("Assignments: %.2f%%\nStudy Hours: %.2f\n", s->assignments, s->hours);
}

/* ---------- KNN model (Version 3.2) ---------- */
static double calculateWeightedDistance(const Student *s, const TrainingData *t) {
    double da = (s->attendance - t->attendance) / 100.0;
    double dm = (s->marks - t->marks) / 100.0;
    double dw = (s->assignments - t->assignments) / 100.0;
    double dh = (s->hours - t->hours) / 10.0;

    return sqrt(featureWeights[0] * da * da +
                featureWeights[1] * dm * dm +
                featureWeights[2] * dw * dw +
                featureWeights[3] * dh * dh);
}

static int predictFromDataset(const Student *s, const TrainingData data[],
                               int count, int k) {
    double nearestDistance[MAX_K];
    int nearestCategory[MAX_K];

    if (k < 1) k = 1;
    if (k > MAX_K) k = MAX_K;
    if (k > count) k = count;

    for (int i = 0; i < k; i++) {
        nearestDistance[i] = DBL_MAX;
        nearestCategory[i] = -1;
    }

    for (int i = 0; i < count; i++) {
        double distance = calculateWeightedDistance(s, &data[i]);
        for (int j = 0; j < k; j++) {
            if (distance < nearestDistance[j]) {
                for (int move = k - 1; move > j; move--) {
                    nearestDistance[move] = nearestDistance[move - 1];
                    nearestCategory[move] = nearestCategory[move - 1];
                }
                nearestDistance[j] = distance;
                nearestCategory[j] = data[i].category;
                break;
            }
        }
    }

    int votes[CLASS_COUNT] = {0};
    for (int i = 0; i < k; i++) {
        if (nearestCategory[i] >= 0 && nearestCategory[i] < CLASS_COUNT)
            votes[nearestCategory[i]]++;
    }

    int best = 0;
    for (int i = 1; i < CLASS_COUNT; i++) {
        if (votes[i] > votes[best]) best = i;
    }
    return best;
}

static Student toStudent(const TrainingData *record) {
    Student sample = {0};
    sample.attendance = record->attendance;
    sample.marks = record->marks;
    sample.assignments = record->assignments;
    sample.hours = record->hours;
    return sample;
}

/* Select K using validation data only; the final test set stays untouched. */
static int selectBestK(void) {
    int bestK = 3; /* Prefer the conventional middle choice when scores tie. */
    double bestAccuracy = -1.0;
    int candidateCount = (int)(sizeof(candidateK) / sizeof(candidateK[0]));

    for (int c = 0; c < candidateCount; c++) {
        int k = candidateK[c];
        int correct = 0;
        for (int i = 0; i < VALIDATION_SIZE; i++) {
            Student sample = toStudent(&validationData[i]);
            int predicted = predictFromDataset(&sample, fitData, FIT_SIZE, k);
            if (predicted == validationData[i].category) correct++;
        }
        double accuracy = (double)correct / VALIDATION_SIZE;
        if (accuracy > bestAccuracy ||
            (fabs(accuracy - bestAccuracy) < 1e-12 && abs(k - 3) < abs(bestK - 3))) {
            bestAccuracy = accuracy;
            bestK = k;
        }
    }
    selectedK = bestK;
    return bestK;
}

static int predictCategory(const Student *s) {
    return predictFromDataset(s, training, TRAIN_SIZE, selectedK);
}

static void evaluateModel(void) {
    int confusion[CLASS_COUNT][CLASS_COUNT] = {{0}};
    int correct = 0;
    int bestK = selectBestK();
    int candidateCount = (int)(sizeof(candidateK) / sizeof(candidateK[0]));

    printf("\n========== AI MODEL EVALUATION (VERSION 3.2) ==========\n");
    printf("Training records: %d (fit: %d, validation: %d)\n",
           TRAIN_SIZE, FIT_SIZE, VALIDATION_SIZE);
    printf("Separate test records: %d\n", TEST_SIZE);

    printf("\nFeature weights (relative importance):\n");
    printf("Attendance: %.1f | Marks: %.1f | Assignments: %.1f | Study hours: %.1f\n",
           featureWeights[0], featureWeights[1], featureWeights[2], featureWeights[3]);

    printf("\n========== K VALUE COMPARISON (VALIDATION SET) ==========\n");
    printf("%-12s %-20s\n", "K VALUE", "VALIDATION ACCURACY");
    for (int c = 0; c < candidateCount; c++) {
        int k = candidateK[c];
        int validationCorrect = 0;
        for (int i = 0; i < VALIDATION_SIZE; i++) {
            Student sample = toStudent(&validationData[i]);
            int predicted = predictFromDataset(&sample, fitData, FIT_SIZE, k);
            if (predicted == validationData[i].category) validationCorrect++;
        }
        printf("K = %-8d %7.2f%%\n", k,
               (double)validationCorrect / VALIDATION_SIZE * 100.0);
    }
    printf("Selected K: %d (chosen using validation data)\n", bestK);

    /* Final evaluation: train on all 96 training records, test on separate 24. */
    for (int i = 0; i < TEST_SIZE; i++) {
        Student sample = toStudent(&testing[i]);
        int actual = testing[i].category;
        int predicted = predictFromDataset(&sample, training, TRAIN_SIZE, bestK);
        confusion[actual][predicted]++;
        if (actual == predicted) correct++;
    }

    printf("\n========== FINAL TEST RESULTS ==========\n");
    printf("Correct predictions: %d/%d\n", correct, TEST_SIZE);
    printf("Incorrect predictions: %d/%d\n", TEST_SIZE - correct, TEST_SIZE);
    printf("Test accuracy: %.2f%%\n", (double)correct / TEST_SIZE * 100.0);

    printf("\n========== CONFUSION MATRIX ==========\n");
    printf("Rows = Actual, Columns = Predicted\n");
    printf("%-25s %10s %10s %10s\n", "ACTUAL", "ON TRACK", "NEEDS", "HIGH");
    for (int i = 0; i < CLASS_COUNT; i++) {
        printf("%-25s", labels[i]);
        for (int j = 0; j < CLASS_COUNT; j++) printf("%10d", confusion[i][j]);
        printf("\n");
    }

    double macroPrecision = 0.0, macroRecall = 0.0, macroF1 = 0.0;
    printf("\n========== CLASS METRICS ==========\n");
    for (int i = 0; i < CLASS_COUNT; i++) {
        int tp = confusion[i][i];
        int fp = 0, fn = 0;
        for (int j = 0; j < CLASS_COUNT; j++) {
            if (j != i) {
                fp += confusion[j][i];
                fn += confusion[i][j];
            }
        }
        double precision = (tp + fp) ? (double)tp / (tp + fp) : 0.0;
        double recall = (tp + fn) ? (double)tp / (tp + fn) : 0.0;
        double f1 = (precision + recall) ?
                    2.0 * precision * recall / (precision + recall) : 0.0;
        macroPrecision += precision;
        macroRecall += recall;
        macroF1 += f1;
        printf("\n%s\nPrecision: %.2f%%\nRecall: %.2f%%\nF1-score: %.2f%%\n",
               labels[i], precision * 100.0, recall * 100.0, f1 * 100.0);
    }
    printf("\n========== MACRO AVERAGE ==========\n");
    printf("Precision: %.2f%%\nRecall: %.2f%%\nF1-score: %.2f%%\n",
           macroPrecision / CLASS_COUNT * 100.0,
           macroRecall / CLASS_COUNT * 100.0,
           macroF1 / CLASS_COUNT * 100.0);
    printf("\nNote: Synthetic demonstration data only; these scores do not establish real-world accuracy.\n");
}

/* ---------- Student management features ---------- */
static void addStudent(void) {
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
        printf("Could not open student database.\n");
        return;
    }
    saveStudent(fp, &s);
    fclose(fp);
    printf("\nStudent registered successfully!\n");
}

static void viewStudents(void) {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;
    int found = 0;
    if (!fp) {
        printf("\nNo student records found.\n");
        return;
    }
    printf("\n========== ALL STUDENTS ==========\n");
    printf("%-8s %-20s %-12s %-10s\n", "ID", "NAME", "ATTENDANCE", "MARKS");
    while (readStudent(fp, &s)) {
        printf("%-8d %-20s %-12.1f %-10.1f\n", s.id, s.name, s.attendance, s.marks);
        found = 1;
    }
    if (!found) printf("No student records found.\n");
    fclose(fp);
}

static void analyzeStudent(void) {
    int id = readInt("\nEnter Student ID: ");
    Student s;
    if (!findStudent(id, &s)) {
        printf("Student not found.\n");
        return;
    }
    displayStudent(&s);
    int result = predictCategory(&s);
    printf("\nKNN Prediction: %s\n", labels[result]);
    printf("\nImprovement Suggestions:\n");
    int suggestionShown = 0;
    if (s.attendance < 75) { printf("- Work towards improving attendance.\n"); suggestionShown = 1; }
    if (s.marks < 60) { printf("- Revise subjects regularly.\n"); suggestionShown = 1; }
    if (s.assignments < 70) { printf("- Complete pending assignments.\n"); suggestionShown = 1; }
    if (s.hours < 3) { printf("- Follow a regular and balanced study schedule.\n"); suggestionShown = 1; }
    if (!suggestionShown) printf("- Maintain your current study routine.\n");
    printf("\nNote: Educational demonstration model only.\n");
}

static void searchStudent(void) {
    int id = readInt("\nEnter Student ID to search: ");
    Student s;
    if (findStudent(id, &s)) {
        printf("\nStudent found!\n");
        displayStudent(&s);
    } else printf("\nStudent not found.\n");
}

/* Safer replacement: rename over the old file without deleting it first. */
static int replaceDatabase(void) {
    if (rename(TEMP_FILE, FILE_NAME) != 0) {
        printf("Could not replace database file. Original file was kept.\n");
        remove(TEMP_FILE);
        return 0;
    }
    return 1;
}

static void updateStudent(void) {
    int id = readInt("\nEnter Student ID to update: ");
    FILE *fp = fopen(FILE_NAME, "r");
    if (!fp) {
        printf("No student database found.\n");
        return;
    }
    FILE *temp = fopen(TEMP_FILE, "w");
    if (!temp) {
        fclose(fp);
        printf("Could not create temporary database.\n");
        return;
    }
    Student s;
    int found = 0;
    while (readStudent(fp, &s)) {
        if (s.id == id) {
            found = 1;
            printf("\nCurrent student information:\n");
            displayStudent(&s);
            printf("\nEnter updated information:\n");
            readName(s.name);
            inputAcademicDetails(&s);
        }
        saveStudent(temp, &s);
    }
    fclose(fp);
    if (fclose(temp) != 0) {
        printf("Error writing temporary database.\n");
        remove(TEMP_FILE);
        return;
    }
    if (!found) {
        remove(TEMP_FILE);
        printf("Student not found.\n");
        return;
    }
    if (replaceDatabase()) printf("\nStudent updated successfully!\n");
}

static void deleteStudent(void) {
    int id = readInt("\nEnter Student ID to delete: ");
    FILE *fp = fopen(FILE_NAME, "r");
    if (!fp) {
        printf("No student database found.\n");
        return;
    }
    FILE *temp = fopen(TEMP_FILE, "w");
    if (!temp) {
        fclose(fp);
        printf("Could not create temporary database.\n");
        return;
    }
    Student s;
    int found = 0;
    while (readStudent(fp, &s)) {
        if (s.id == id) found = 1;
        else saveStudent(temp, &s);
    }
    fclose(fp);
    if (fclose(temp) != 0) {
        printf("Error writing temporary database.\n");
        remove(TEMP_FILE);
        return;
    }
    if (!found) {
        remove(TEMP_FILE);
        printf("Student not found.\n");
        return;
    }
    if (replaceDatabase()) printf("\nStudent deleted successfully!\n");
}

static void showStatistics(void) {
    FILE *fp = fopen(FILE_NAME, "r");
    Student s;
    if (!fp) {
        printf("\nNo student records available.\n");
        return;
    }
    int total = 0, categoryCount[CLASS_COUNT] = {0};
    double totalMarks = 0.0, totalAttendance = 0.0;
    while (readStudent(fp, &s)) {
        int category = predictCategory(&s);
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
    printf("Total Students: %d\nAverage Marks: %.2f\nAverage Attendance: %.2f%%\n",
           total, totalMarks / total, totalAttendance / total);
    printf("\nPrediction Categories:\n");
    for (int i = 0; i < CLASS_COUNT; i++) printf("%s: %d\n", labels[i], categoryCount[i]);
}


/* ---------- Dashboard JSON export ---------- */

static void printJsonString(const char *s) {
    putchar('"');
    while (*s) {
        unsigned char c = (unsigned char)*s++;
        switch (c) {
            case '"': printf("\\\""); break;
            case '\\': printf("\\\\"); break;
            case '\n': printf("\\n"); break;
            case '\r': printf("\\r"); break;
            case '\t': printf("\\t"); break;
            default:
                if (c < 32) printf("\\u%04x", c);
                else putchar(c);
        }
    }
    putchar('"');
}

static int exportDashboardJson(void) {
    int bestK = selectBestK();
    int confusion[CLASS_COUNT][CLASS_COUNT] = {{0}};
    int correct = 0;
    double precision[CLASS_COUNT] = {0};
    double recall[CLASS_COUNT] = {0};
    double f1[CLASS_COUNT] = {0};
    double macroPrecision = 0.0;
    double macroRecall = 0.0;
    double macroF1 = 0.0;

    for (int i = 0; i < TEST_SIZE; i++) {
        Student sample = toStudent(&testing[i]);
        int actual = testing[i].category;
        int predicted = predictFromDataset(&sample, training, TRAIN_SIZE, bestK);
        confusion[actual][predicted]++;
        if (actual == predicted) correct++;
    }

    for (int i = 0; i < CLASS_COUNT; i++) {
        int tp = confusion[i][i];
        int fp = 0, fn = 0;

        for (int j = 0; j < CLASS_COUNT; j++) {
            if (j != i) {
                fp += confusion[j][i];
                fn += confusion[i][j];
            }
        }

        precision[i] = (tp + fp) ? (double)tp / (tp + fp) : 0.0;
        recall[i] = (tp + fn) ? (double)tp / (tp + fn) : 0.0;
        f1[i] = (precision[i] + recall[i])
                    ? 2.0 * precision[i] * recall[i] /
                      (precision[i] + recall[i])
                    : 0.0;

        macroPrecision += precision[i];
        macroRecall += recall[i];
        macroF1 += f1[i];
    }

    macroPrecision /= CLASS_COUNT;
    macroRecall /= CLASS_COUNT;
    macroF1 /= CLASS_COUNT;

    FILE *fp = fopen(FILE_NAME, "r");
    int databaseAvailable = (fp != NULL);

    printf("{\"model\":{\"algorithm\":\"Weighted KNN\","
           "\"selectedK\":%d,\"trainingRecords\":%d,"
           "\"fitRecords\":%d,\"validationRecords\":%d,"
           "\"featureWeights\":{\"attendance\":%.1f,\"marks\":%.1f,"
           "\"assignments\":%.1f,\"studyHours\":%.1f},"
           "\"trainingData\":\"synthetic demonstration data\"},",
           bestK, TRAIN_SIZE, FIT_SIZE, VALIDATION_SIZE,
           featureWeights[0], featureWeights[1],
           featureWeights[2], featureWeights[3]);

    printf("\"evaluation\":{\"testRecords\":%d,\"correct\":%d,"
           "\"incorrect\":%d,\"accuracy\":%.2f,"
           "\"macroPrecision\":%.2f,\"macroRecall\":%.2f,"
           "\"macroF1\":%.2f,\"confusionMatrix\":[",
           TEST_SIZE, correct, TEST_SIZE - correct,
           (double)correct / TEST_SIZE * 100.0,
           macroPrecision * 100.0,
           macroRecall * 100.0,
           macroF1 * 100.0);

    for (int i = 0; i < CLASS_COUNT; i++) {
        if (i) putchar(',');
        putchar('[');
        for (int j = 0; j < CLASS_COUNT; j++) {
            if (j) putchar(',');
            printf("%d", confusion[i][j]);
        }
        putchar(']');
    }

    printf("],\"classMetrics\":[");
    for (int i = 0; i < CLASS_COUNT; i++) {
        if (i) putchar(',');
        printf("{\"category\":");
        printJsonString(labels[i]);
        printf(",\"precision\":%.2f,\"recall\":%.2f,\"f1\":%.2f}",
               precision[i] * 100.0,
               recall[i] * 100.0,
               f1[i] * 100.0);
    }
    printf("]},\"students\":[");

    if (fp) {
        Student s;
        int first = 1;

        while (readStudent(fp, &s)) {
            int category = predictCategory(&s);

            if (!first) putchar(',');
            first = 0;

            printf("{\"id\":%d,\"name\":", s.id);
            printJsonString(s.name);
            printf(",\"attendance\":%.2f,\"marks\":%.2f,"
                   "\"assignments\":%.2f,\"hours\":%.2f,"
                   "\"predictedCategory\":",
                   s.attendance, s.marks, s.assignments, s.hours);
            printJsonString(labels[category]);
            printf(",\"categoryIndex\":%d}", category);
        }
        fclose(fp);
    }

    printf("],\"databaseAvailable\":%s}\n",
           databaseAvailable ? "true" : "false");

    return 0;
}

/* ---------- End dashboard JSON export ---------- */

int main(int argc, char *argv[]) {
    initializeDataset();
    if (argc > 1 && strcmp(argv[1], "--dashboard-json") == 0) {
        return exportDashboardJson();
    }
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
        printf("9. AI Model Evaluation (Version 3.2)\n");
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
            case 8: printf("\nThank you for using the system!\n"); return 0;
            case 9: evaluateModel(); break;
            default: printf("\nInvalid choice. Try again.\n");
        }
    }
}
