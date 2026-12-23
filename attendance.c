/*
 * Student Attendance Tracker
 * Concepts: functions, structures, pointers, binary file handling
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define FILE_NAME "attendance.dat"
#define NAME_LEN  40
#define MIN_PERCENT 75.0f

typedef struct {
    int  rollNo;
    char name[NAME_LEN];
    int  held;          /* classes held     */
    int  present;       /* classes attended */
    long lastDate;      /* last date marked, as YYYYMMDD */
} Student;

/* ---------- function prototypes ---------- */
void  readLine(char *text, int size);
int   readInt(const char *prompt);
float percentage(const Student *s);
int   findStudent(int rollNo, Student *s);
void  addStudent(void);
void  markAttendance(void);
void  listStudents(int shortageOnly);
void  searchStudent(void);
void  printHeading(void);
void  printRow(const Student *s);

/* Reads one line of input and removes the newline */
void readLine(char *text, int size)
{
    int c;

    if (fgets(text, size, stdin) == NULL)
        exit(0);                        /* input closed */
    if (strchr(text, '\n') == NULL)     /* discard extra characters */
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    text[strcspn(text, "\n")] = '\0';
}

/* Repeats the prompt until a whole number is typed */
int readInt(const char *prompt)
{
    char line[20];
    int value;

    for (;;) {
        printf("%s", prompt);
        readLine(line, sizeof(line));
        if (sscanf(line, "%d", &value) == 1)
            return value;
        printf("Please enter a number.\n");
    }
}

float percentage(const Student *s)
{
    if (s->held == 0)
        return 0.0f;                    /* avoid division by zero */
    return 100.0f * s->present / s->held;
}

/* Returns 1 and fills *s if the roll number is in the file */
int findStudent(int rollNo, Student *s)
{
    FILE *fp = fopen(FILE_NAME, "rb");

    if (fp == NULL)
        return 0;
    while (fread(s, sizeof(Student), 1, fp) == 1) {
        if (s->rollNo == rollNo) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

void addStudent(void)
{
    Student s, old;
    FILE *fp;

    memset(&s, 0, sizeof(s));
    s.rollNo = readInt("Enter roll number : ");
    if (s.rollNo <= 0) {
        printf("Error: roll number must be positive.\n");
        return;
    }
    if (findStudent(s.rollNo, &old)) {
        printf("Error: roll number %d already exists.\n", s.rollNo);
        return;
    }
    printf("Enter name : ");
    readLine(s.name, NAME_LEN);
    if (s.name[0] == '\0') {
        printf("Error: name cannot be empty.\n");
        return;
    }
    fp = fopen(FILE_NAME, "ab");
    if (fp == NULL) {
        printf("Error: cannot open file.\n");
        return;
    }
    if (fwrite(&s, sizeof(Student), 1, fp) == 1)
        printf("Student added successfully.\n");
    else
        printf("Error: record not saved.\n");
    fclose(fp);
}

void markAttendance(void)
{
    Student s;
    char line[10], status;
    int day, month, year, marked = 0;
    long date;
    FILE *fp = fopen(FILE_NAME, "r+b");

    if (fp == NULL) {
        printf("No records found.\n");
        return;
    }
    day   = readInt("Enter day (1-31)   : ");
    month = readInt("Enter month (1-12) : ");
    year  = readInt("Enter year         : ");
    if (day < 1 || day > 31 || month < 1 || month > 12
            || year < 2000 || year > 2100) {
        printf("Error: invalid date.\n");
        fclose(fp);
        return;
    }
    date = year * 10000L + month * 100 + day;

    while (fread(&s, sizeof(Student), 1, fp) == 1) {
        if (date <= s.lastDate) {       /* stops double marking */
            printf("%d %s: already marked up to this date.\n",
                   s.rollNo, s.name);
            continue;
        }
        do {
            printf("%d %s (P/A): ", s.rollNo, s.name);
            readLine(line, sizeof(line));
            status = (char)toupper((unsigned char)line[0]);
        } while (status != 'P' && status != 'A');

        s.held++;
        if (status == 'P')
            s.present++;
        s.lastDate = date;

        /* go back one record and overwrite it */
        fseek(fp, -(long)sizeof(Student), SEEK_CUR);
        fwrite(&s, sizeof(Student), 1, fp);
        fseek(fp, 0L, SEEK_CUR);        /* needed before next fread */
        marked++;
    }
    fclose(fp);
    printf("Attendance marked for %d student(s).\n", marked);
}

void printHeading(void)
{
    printf("\n%-6s %-20s %5s %8s %8s\n",
           "Roll", "Name", "Held", "Present", "Percent");
    printf("---------------------------------------------------\n");
}

void printRow(const Student *s)
{
    printf("%-6d %-20.20s %5d %8d %7.2f%%\n",
           s->rollNo, s->name, s->held, s->present, percentage(s));
}

/* shortageOnly = 1 lists only students below 75% */
void listStudents(int shortageOnly)
{
    Student s;
    int count = 0;
    FILE *fp = fopen(FILE_NAME, "rb");

    if (fp == NULL) {
        printf("No records found.\n");
        return;
    }
    printHeading();
    while (fread(&s, sizeof(Student), 1, fp) == 1) {
        if (shortageOnly && (s.held == 0 || percentage(&s) >= MIN_PERCENT))
            continue;
        printRow(&s);
        count++;
    }
    fclose(fp);
    printf("---------------------------------------------------\n");
    printf("Students listed: %d\n", count);
}

void searchStudent(void)
{
    Student s;
    int rollNo = readInt("Enter roll number to search: ");

    if (findStudent(rollNo, &s)) {
        printHeading();
        printRow(&s);
    } else {
        printf("Roll number %d not found.\n", rollNo);
    }
}

int main(void)
{
    int choice;

    do {
        printf("\n===== STUDENT ATTENDANCE TRACKER =====\n");
        printf("1. Add student\n");
        printf("2. Mark attendance\n");
        printf("3. Display all students\n");
        printf("4. Search student\n");
        printf("5. List students below 75%%\n");
        printf("6. Exit\n");
        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1: addStudent();     break;
            case 2: markAttendance(); break;
            case 3: listStudents(0);  break;
            case 4: searchStudent();  break;
            case 5: listStudents(1);  break;
            case 6: printf("Thank you.\n"); break;
            default: printf("Invalid choice. Try again.\n");
        }
    } while (choice != 6);

    return 0;
}
