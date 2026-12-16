
#include <stdio.h>
#include <math.h>

#define N 15
#define K 3

typedef struct {
    double attendance;
    double marks;
    double assignments;
    double hours;
    int category;
} Student;

Student training[N] = {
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

double distance(Student a, Student b) {
    return sqrt(
        pow((a.attendance - b.attendance) / 100.0, 2) +
        pow((a.marks - b.marks) / 100.0, 2) +
        pow((a.assignments - b.assignments) / 100.0, 2) +
        pow((a.hours - b.hours) / 10.0, 2)
    );
}

void predict(Student input) {
    double distances[N];
    int count[3] = {0, 0, 0};
    int nearest = 0;

    for (int i = 0; i < N; i++) {
        distances[i] = distance(input, training[i]);
    }

    // Find K nearest neighbours
    for (int i = 0; i < K; i++) {
        for (int j = i + 1; j < N; j++) {
            if (distances[j] < distances[i]) {
                double temp = distances[i];
                distances[i] = distances[j];
                distances[j] = temp;

                Student tempStudent = training[i];
                training[i] = training[j];
                training[j] = tempStudent;
            }
        }
        count[training[i].category]++;
    }

    // Majority voting
    int result = training[0].category;
    for (int i = 0; i < 3; i++) {
        if (count[i] > count[result]) {
            result = i;
        }
    }

    printf("\n========== PREDICTION ==========\n");
    printf("Result: %s\n", labels[result]);

    printf("\nImprovement Suggestions:\n");

    if (input.attendance < 75)
        printf("- Work towards improving attendance.\n");

    if (input.marks < 60)
        printf("- Practise subjects and revise regularly.\n");

    if (input.assignments < 70)
        printf("- Try to complete pending assignments.\n");

    if (input.hours < 3)
        printf("- Consider following a regular study schedule.\n");

    if (input.attendance >= 75 &&
        input.marks >= 60 &&
        input.assignments >= 70 &&
        input.hours >= 3)
        printf("- Maintain your current study routine.\n");

    printf("\nNote: This is an educational prototype.\n");
}

int main() {
    Student s;

    printf("====================================\n");
    printf("  SMART ACADEMIC RISK PREDICTOR\n");
    printf("====================================\n");

    printf("\nEnter Attendance (0-100): ");
    if (scanf("%lf", &s.attendance) != 1)
        return 1;

    printf("Enter Internal Marks (0-100): ");
    if (scanf("%lf", &s.marks) != 1)
        return 1;

    printf("Enter Assignment Completion (0-100): ");
    if (scanf("%lf", &s.assignments) != 1)
        return 1;

    printf("Enter Daily Study Hours (0-10): ");
    if (scanf("%lf", &s.hours) != 1)
        return 1;

    if (s.attendance < 0 || s.attendance > 100 ||
        s.marks < 0 || s.marks > 100 ||
        s.assignments < 0 || s.assignments > 100 ||
        s.hours < 0 || s.hours > 10) {
        printf("Invalid input! Please enter values in range.\n");
        return 1;
    }

    predict(s);

    return 0;
}
