/*
 * Digital Crime Investigation System (PF Lab Project)
 * Console based program written in C.
 *
 * Concepts used: structures, arrays, functions, loops, if/else,
 * switch menus, strings, file handling, searching, bubble sort.
 *
 * Data is saved in: cases.dat, suspects.dat, investigators.dat, evidence.dat
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_RECORDS 100

/* ---------------- Structures ---------------- */
/* Status values are stored as numbers (0, 1, 2) and shown as words
   using the name arrays below. */
typedef struct {
    int  id;
    char title[50];
    char crimeType[30];
    char description[100];
    int  investigatorId;      /* 0 = not assigned */
    int  status;
} Case;

typedef struct {
    int  id;
    char name[40];
    char contact[30];
    int  caseId;
    int  status;
    int  riskLevel;
} Suspect;

typedef struct {
    int  id;
    char name[40];
    char contact[30];
    char specialization[40];
} Investigator;

typedef struct {
    int  id;
    int  caseId;
    char type[30];
    char description[100];
    char collectionDate[12];  /* DD-MM-YYYY */
    char location[80];
    int  status;
} Evidence;

/* ---------------- Global data (our "database") ---------------- */
Case         cases[MAX_RECORDS];         int caseCount = 0;
Suspect      suspects[MAX_RECORDS];      int suspectCount = 0;
Investigator investigators[MAX_RECORDS]; int investigatorCount = 0;
Evidence     evidences[MAX_RECORDS];     int evidenceCount = 0;

const char *caseStatusNames[]     = {"Open", "Under Investigation", "Closed"};
const char *suspectStatusNames[]  = {"Under Investigation", "Cleared"};
const char *riskNames[]           = {"Low", "Medium", "High"};
const char *evidenceStatusNames[] = {"Collected", "Under Examination", "Archived"};

/* ---------------- Input helpers ---------------- */
/* We read everything with fgets because scanf leaves the newline
   in the buffer and breaks the next fgets. */
void readLine(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL)
        buf[0] = '\0';
    buf[strcspn(buf, "\n")] = '\0';     /* remove the newline */
}

int readInt(const char *prompt)
{
    char line[50];
    int value;
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == NULL) return 0;
        if (sscanf(line, "%d", &value) == 1) return value;
        printf("  Invalid number, try again.\n");
    }
}

/* Shows the options 1..n and returns the chosen index (0..n-1) */
int selectOption(const char *title, const char *names[], int n)
{
    int i, choice;
    printf("%s\n", title);
    for (i = 0; i < n; i++)
        printf("  %d. %s\n", i + 1, names[i]);
    do {
        choice = readInt("  Choose: ");
    } while (choice < 1 || choice > n);
    return choice - 1;
}

/* ---------------- Find functions (linear search) ----------------
   They return the array index, or -1 if the ID is not found. */
int findCase(int id)
{
    int i;
    for (i = 0; i < caseCount; i++)
        if (cases[i].id == id) return i;
    return -1;
}

int findSuspect(int id)
{
    int i;
    for (i = 0; i < suspectCount; i++)
        if (suspects[i].id == id) return i;
    return -1;
}

int findInvestigator(int id)
{
    int i;
    for (i = 0; i < investigatorCount; i++)
        if (investigators[i].id == id) return i;
    return -1;
}

int findEvidence(int id)
{
    int i;
    for (i = 0; i < evidenceCount; i++)
        if (evidences[i].id == id) return i;
    return -1;
}

/* ---------------- Evidence & Date helpers ---------------- */
/* Counts how many evidence items are linked to a given case ID */
int countEvidenceForCase(int caseId)
{
    int i, count = 0;
    for (i = 0; i < evidenceCount; i++)
        if (evidences[i].caseId == caseId) count++;
    return count;
}

/* Counts how many suspects are linked to a given case ID */
int countSuspectsForCase(int caseId)
{
    int i, count = 0;
    for (i = 0; i < suspectCount; i++)
        if (suspects[i].caseId == caseId) count++;
    return count;
}

/* Translates evidence count for a suspect's case into a readable strength label */
const char *evidenceBackingLabel(int evCount)
{
    if (evCount == 0) return "No Direct Evidence";
    if (evCount <= 2) return "Moderate Backing";
    return "Strong Evidence Backing";
}

/* Converts DD-MM-YYYY to YYYYMMDD integer for easy chronological comparison */
int dateToComparable(const char *date)
{
    int d = 0, m = 0, y = 0;
    if (sscanf(date, "%d-%d-%d", &d, &m, &y) != 3) return 0;
    return y * 10000 + m * 100 + d;
}

bool validateDate(const char *date)
{
    int day, month, year;
    if (sscanf(date, "%d-%d-%d", &day, &month, &year) != 3) {
        printf("  Invalid date format. Use DD-MM-YYYY.\n");
        return false;
    }
    if (day < 1 || day > 31 || month < 1 || month > 12 || year < 1900 || year > 2026) {
        printf("  Invalid date values.\n");
        return false;
    }
    return true;
}

/* ---------------- File handling ----------------
   Each file stores the record count first, then the whole array. */
void saveArray(const char *file, void *data, int size, int count)
{
    FILE *fp = fopen(file, "wb");
    if (fp == NULL) {
        printf("Could not write %s\n", file);
        return;
    }
    fwrite(&count, sizeof(int), 1, fp);
    fwrite(data, size, count, fp);
    fclose(fp);
}

int loadArray(const char *file, void *data, int size)
{
    int count = 0;
    FILE *fp = fopen(file, "rb");
    if (fp == NULL) return 0;           /* first run: no file yet */
    fread(&count, sizeof(int), 1, fp);
    if (count < 0 || count > MAX_RECORDS) count = 0;
    fread(data, size, count, fp);
    fclose(fp);
    return count;
}

void saveRecords(void)
{
    saveArray("cases.dat", cases, sizeof(Case), caseCount);
    saveArray("suspects.dat", suspects, sizeof(Suspect), suspectCount);
    saveArray("investigators.dat", investigators, sizeof(Investigator), investigatorCount);
    saveArray("evidence.dat", evidences, sizeof(Evidence), evidenceCount);
}

void loadRecords(void)
{
    caseCount = loadArray("cases.dat", cases, sizeof(Case));
    suspectCount = loadArray("suspects.dat", suspects, sizeof(Suspect));
    investigatorCount = loadArray("investigators.dat", investigators, sizeof(Investigator));
    evidenceCount = loadArray("evidence.dat", evidences, sizeof(Evidence));
}

/* ---------------- Investigator management ---------------- */
void printInvestigator(int i)
{
    printf("  ID: %d | Name: %s | Contact: %s | Specialization: %s\n",
           investigators[i].id, investigators[i].name,
           investigators[i].contact, investigators[i].specialization);
}

void viewInvestigators(void)
{
    int i;
    if (investigatorCount == 0)
        printf("  No investigators stored.\n");
    for (i = 0; i < investigatorCount; i++)
        printInvestigator(i);
}

void addInvestigator(void)
{
    Investigator inv;
    if (investigatorCount >= MAX_RECORDS) { printf("  List is full.\n"); return; }
    inv.id = readInt("  Investigator ID: ");
    if (inv.id <= 0 || findInvestigator(inv.id) != -1) {
        printf("  ID must be positive and unique.\n");
        return;
    }
    readLine("  Name: ", inv.name, sizeof(inv.name));
    readLine("  Contact: ", inv.contact, sizeof(inv.contact));
    readLine("  Specialization: ", inv.specialization, sizeof(inv.specialization));
    investigators[investigatorCount++] = inv;
    saveRecords();
    printf("  Investigator added.\n");
}

void searchInvestigator(void)
{
    int i = findInvestigator(readInt("  Investigator ID to search: "));
    if (i == -1) printf("  Not found.\n");
    else printInvestigator(i);
}

void updateInvestigator(void)
{
    int i = findInvestigator(readInt("  Investigator ID to update: "));
    if (i == -1) { printf("  Not found.\n"); return; }
    readLine("  New name: ", investigators[i].name, sizeof(investigators[i].name));
    readLine("  New contact: ", investigators[i].contact, sizeof(investigators[i].contact));
    readLine("  New specialization: ", investigators[i].specialization,
             sizeof(investigators[i].specialization));
    saveRecords();
    printf("  Investigator updated.\n");
}

void deleteInvestigator(void)
{
    int i, j, id;
    id = readInt("  Investigator ID to delete: ");
    i = findInvestigator(id);
    if (i == -1) { printf("  Not found.\n"); return; }
    for (j = i; j < investigatorCount - 1; j++)   /* shift records left */
        investigators[j] = investigators[j + 1];
    investigatorCount--;
    for (j = 0; j < caseCount; j++)               /* unassign from cases */
        if (cases[j].investigatorId == id) cases[j].investigatorId = 0;
    saveRecords();
    printf("  Investigator deleted.\n");
}

void investigatorMenu(void)
{
    int choice;
    do {
        printf("\n--- INVESTIGATORS ---\n1. Add\n2. View all\n3. Search\n4. Update\n5. Delete\n0. Back\n");
        choice = readInt("Choice: ");
        switch (choice) {
            case 1: addInvestigator(); break;
            case 2: viewInvestigators(); break;
            case 3: searchInvestigator(); break;
            case 4: updateInvestigator(); break;
            case 5: deleteInvestigator(); break;
            case 0: break;
            default: printf("  Invalid choice.\n");
        }
    } while (choice != 0);
}

/* ---------------- Case management ---------------- */
void printCase(int i)
{
    int inv = findInvestigator(cases[i].investigatorId);
    printf("  Case ID: %d | Title: %s | Type: %s\n",
           cases[i].id, cases[i].title, cases[i].crimeType);
    printf("    Description: %s\n", cases[i].description);
    printf("    Status: %s | Investigator: ", caseStatusNames[cases[i].status]);
    if (inv == -1) printf("Not assigned\n");
    else printf("%s (ID %d)\n", investigators[inv].name, investigators[inv].id);
}

/* Asks for an investigator ID and checks that it exists (0 = none) */
int chooseInvestigator(void)
{
    int id;
    if (investigatorCount == 0) {
        printf("  (No investigators yet - case will be unassigned.)\n");
        return 0;
    }
    viewInvestigators();
    do {
        id = readInt("  Enter investigator ID (0 for none): ");
    } while (id != 0 && findInvestigator(id) == -1);
    return id;
}

void addCase(void)
{
    Case c;
    if (caseCount >= MAX_RECORDS) { printf("  List is full.\n"); return; }
    c.id = readInt("  Case ID: ");
    if (c.id <= 0 || findCase(c.id) != -1) {
        printf("  ID must be positive and unique.\n");
        return;
    }
    readLine("  Title: ", c.title, sizeof(c.title));
    readLine("  Crime type: ", c.crimeType, sizeof(c.crimeType));
    readLine("  Description: ", c.description, sizeof(c.description));
    c.investigatorId = chooseInvestigator();
    c.status = selectOption("  Case status:", caseStatusNames, 3);
    cases[caseCount++] = c;
    saveRecords();
    printf("  Case added.\n");
}

void viewCases(void)
{
    int i;
    if (caseCount == 0)
        printf("  No cases stored.\n");
    for (i = 0; i < caseCount; i++)
        printCase(i);
}

void searchCase(void)
{
    int i = findCase(readInt("  Case ID to search: "));
    if (i == -1) printf("  Not found.\n");
    else printCase(i);
}

void assignInvestigator(void)
{
    int i = findCase(readInt("  Case ID: "));
    if (i == -1) { printf("  Case not found.\n"); return; }
    cases[i].investigatorId = chooseInvestigator();
    saveRecords();
    printf("  Investigator assigned.\n");
}

void updateCase(void)
{
    int i, choice;
    i = findCase(readInt("  Case ID to update: "));
    if (i == -1) { printf("  Not found.\n"); return; }
    printf("  1. Title\n  2. Crime type\n  3. Description\n  4. Status\n");
    choice = readInt("  What to update: ");
    switch (choice) {
        case 1: readLine("  New title: ", cases[i].title, sizeof(cases[i].title)); break;
        case 2: readLine("  New crime type: ", cases[i].crimeType, sizeof(cases[i].crimeType)); break;
        case 3: readLine("  New description: ", cases[i].description, sizeof(cases[i].description)); break;
        case 4: cases[i].status = selectOption("  New status:", caseStatusNames, 3); break;
        default: printf("  Invalid choice.\n"); return;
    }
    saveRecords();
    printf("  Case updated.\n");
}

void deleteCase(void)
{
    int i, j;
    i = findCase(readInt("  Case ID to delete: "));
    if (i == -1) { printf("  Not found.\n"); return; }
    for (j = i; j < caseCount - 1; j++)
        cases[j] = cases[j + 1];
    caseCount--;
    saveRecords();
    printf("  Case deleted.\n");
}

void caseMenu(void)
{
    int choice;
    do {
        printf("\n--- CASES ---\n1. Add\n2. View all\n3. Search\n4. Update\n5. Delete\n6. Assign investigator\n0. Back\n");
        choice = readInt("Choice: ");
        switch (choice) {
            case 1: addCase(); break;
            case 2: viewCases(); break;
            case 3: searchCase(); break;
            case 4: updateCase(); break;
            case 5: deleteCase(); break;
            case 6: assignInvestigator(); break;
            case 0: break;
            default: printf("  Invalid choice.\n");
        }
    } while (choice != 0);
}

/* ---------------- Investigator profile ---------------- */
void viewInvestigatorProfile(void)
{
    int id = readInt("  Enter Investigator ID: ");
    int idx = findInvestigator(id);
    int i, total = 0, openCount = 0, underCount = 0, closedCount = 0;
    int linkedSuspects = 0, linkedEvidence = 0;
    int filter;

    if (idx == -1) {
        printf("  Investigator not found.\n");
        return;
    }

    for (i = 0; i < caseCount; i++) {
        if (cases[i].investigatorId == id) {
            total++;
            if (cases[i].status == 0) openCount++;
            else if (cases[i].status == 1) underCount++;
            else if (cases[i].status == 2) closedCount++;
            linkedSuspects += countSuspectsForCase(cases[i].id);
            linkedEvidence += countEvidenceForCase(cases[i].id);
        }
    }

    printf("\n====== INVESTIGATOR PROFILE ======\n");
    printf("  ID             : %d\n", investigators[idx].id);
    printf("  Name           : %s\n", investigators[idx].name);
    printf("  Contact        : %s\n", investigators[idx].contact);
    printf("  Specialization : %s\n", investigators[idx].specialization);
    printf("  ----------------------------------\n");
    printf("  Total Cases    : %d\n", total);
    printf("    Open         : %d\n", openCount);
    printf("    Under Inv.   : %d\n", underCount);
    printf("    Closed       : %d\n", closedCount);
    printf("  Linked Suspects: %d | Linked Evidence: %d\n", linkedSuspects, linkedEvidence);

    if (total == 0) {
        printf("  No cases assigned to this investigator.\n");
        return;
    }

    printf("\n  Filter assigned cases:\n");
    printf("  1. All statuses\n  2. Open only\n  3. Under Investigation only\n  4. Closed only\n");
    filter = readInt("  Choice: ");

    int shown = 0;
    for (i = 0; i < caseCount; i++) {
        if (cases[i].investigatorId != id) continue;
        if (filter == 2 && cases[i].status != 0) continue;
        if (filter == 3 && cases[i].status != 1) continue;
        if (filter == 4 && cases[i].status != 2) continue;
        if (filter < 1 || filter > 4) continue;
        printCase(i);
        shown++;
    }
    if (shown == 0)
        printf("  No cases match the selected status filter.\n");
}

/* ---------------- Suspect management ---------------- */
void printSuspect(int i)
{
    int evCount = countEvidenceForCase(suspects[i].caseId);
    printf("  Suspect ID: %d | Name: %s | Contact: %s | Case ID: %d\n",
           suspects[i].id, suspects[i].name, suspects[i].contact, suspects[i].caseId);
    printf("    Status: %s | Risk level: %s\n",
           suspectStatusNames[suspects[i].status], riskNames[suspects[i].riskLevel]);
    printf("    Evidence count (Case #%d): %d | Strength: %s\n",
           suspects[i].caseId, evCount, evidenceBackingLabel(evCount));
}

void addSuspect(void)
{
    Suspect s;
    if (suspectCount >= MAX_RECORDS) { printf("  List is full.\n"); return; }
    s.id = readInt("  Suspect ID: ");
    if (s.id <= 0 || findSuspect(s.id) != -1) {
        printf("  ID must be positive and unique.\n");
        return;
    }
    readLine("  Name: ", s.name, sizeof(s.name));
    readLine("  Contact: ", s.contact, sizeof(s.contact));
    s.caseId = readInt("  Related case ID: ");
    if (findCase(s.caseId) == -1) {
        printf("  That case does not exist. Add the case first.\n");
        return;
    }
    s.status = selectOption("  Suspect status:", suspectStatusNames, 2);
    s.riskLevel = selectOption("  Risk level:", riskNames, 3);
    suspects[suspectCount++] = s;
    saveRecords();
    printf("  Suspect added.\n");
}

void viewSuspects(void)
{
    int i;
    if (suspectCount == 0)
        printf("  No suspects stored.\n");
    for (i = 0; i < suspectCount; i++)
        printSuspect(i);
}

void searchSuspect(void)
{
    int i = findSuspect(readInt("  Suspect ID to search: "));
    if (i == -1) printf("  Not found.\n");
    else printSuspect(i);
}

void updateSuspect(void)
{
    int i, choice;
    i = findSuspect(readInt("  Suspect ID to update: "));
    if (i == -1) { printf("  Not found.\n"); return; }
    printf("  1. Contact\n  2. Status\n  3. Risk level\n");
    choice = readInt("  What to update: ");
    switch (choice) {
        case 1: readLine("  New contact: ", suspects[i].contact, sizeof(suspects[i].contact)); break;
        case 2: suspects[i].status = selectOption("  New status:", suspectStatusNames, 2); break;
        case 3: suspects[i].riskLevel = selectOption("  New risk level:", riskNames, 3); break;
        default: printf("  Invalid choice.\n"); return;
    }
    saveRecords();
    printf("  Suspect updated.\n");
}

void deleteSuspect(void)
{
    int i, j;
    i = findSuspect(readInt("  Suspect ID to delete: "));
    if (i == -1) { printf("  Not found.\n"); return; }
    for (j = i; j < suspectCount - 1; j++)
        suspects[j] = suspects[j + 1];
    suspectCount--;
    saveRecords();
    printf("  Suspect deleted.\n");
}

void suspectMenu(void)
{
    int choice;
    do {
        printf("\n--- SUSPECTS ---\n1. Add\n2. View all\n3. Search\n4. Update\n5. Delete\n0. Back\n");
        choice = readInt("Choice: ");
        switch (choice) {
            case 1: addSuspect(); break;
            case 2: viewSuspects(); break;
            case 3: searchSuspect(); break;
            case 4: updateSuspect(); break;
            case 5: deleteSuspect(); break;
            case 0: break;
            default: printf("  Invalid choice.\n");
        }
    } while (choice != 0);
}

/* ---------------- Digital evidence management ---------------- */
void printEvidence(int i)
{
    printf("  Evidence ID: %d | Case ID: %d | Type: %s\n",
           evidences[i].id, evidences[i].caseId, evidences[i].type);
    printf("    Description: %s\n", evidences[i].description);
    printf("    Collected: %s | Location/File: %s\n",
           evidences[i].collectionDate, evidences[i].location);
    printf("    Status: %s\n", evidenceStatusNames[evidences[i].status]);
}

void addEvidence(void)
{
    Evidence e;
    if (evidenceCount >= MAX_RECORDS) { printf("  List is full.\n"); return; }
    e.id = readInt("  Evidence ID: ");
    if (e.id <= 0 || findEvidence(e.id) != -1) {
        printf("  ID must be positive and unique.\n");
        return;
    }
    e.caseId = readInt("  Related case ID: ");
    if (findCase(e.caseId) == -1) {
        printf("  That case does not exist. Add the case first.\n");
        return;
    }
    readLine("  Evidence type: ", e.type, sizeof(e.type));
    readLine("  Description: ", e.description, sizeof(e.description));
    readLine("  Collection date (DD-MM-YYYY): ", e.collectionDate, sizeof(e.collectionDate));
    if (!validateDate(e.collectionDate)) {
        printf("  Invalid collection date.\n");
        return;
    }
    readLine("  Storage location / file name: ", e.location, sizeof(e.location));
    e.status = selectOption("  Evidence status:", evidenceStatusNames, 3);
    evidences[evidenceCount++] = e;
    saveRecords();
    printf("  Evidence added.\n");
}

void viewEvidence(void)
{
    int i;
    if (evidenceCount == 0)
        printf("  No evidence stored.\n");
    for (i = 0; i < evidenceCount; i++)
        printEvidence(i);
}

void searchEvidence(void)
{
    int i = findEvidence(readInt("  Evidence ID to search: "));
    if (i == -1) printf("  Not found.\n");
    else printEvidence(i);
}

void updateEvidence(void)
{
    int i, choice;
    i = findEvidence(readInt("  Evidence ID to update: "));
    if (i == -1) { printf("  Not found.\n"); return; }
    printf("  1. Description\n  2. Storage location / file name\n  3. Status\n");
    choice = readInt("  What to update: ");
    switch (choice) {
        case 1: readLine("  New description: ", evidences[i].description, sizeof(evidences[i].description)); break;
        case 2: readLine("  New location: ", evidences[i].location, sizeof(evidences[i].location)); break;
        case 3: evidences[i].status = selectOption("  New status:", evidenceStatusNames, 3); break;
        default: printf("  Invalid choice.\n"); return;
    }
    saveRecords();
    printf("  Evidence updated.\n");
}

void deleteEvidence(void)
{
    int i, j;
    i = findEvidence(readInt("  Evidence ID to delete: "));
    if (i == -1) { printf("  Not found.\n"); return; }
    for (j = i; j < evidenceCount - 1; j++)
        evidences[j] = evidences[j + 1];
    evidenceCount--;
    saveRecords();
    printf("  Evidence deleted.\n");
}

void evidenceMenu(void)
{
    int choice;
    do {
        printf("\n--- DIGITAL EVIDENCE ---\n1. Add\n2. View all\n3. Search\n4. Update\n5. Delete\n0. Back\n");
        choice = readInt("Choice: ");
        switch (choice) {
            case 1: addEvidence(); break;
            case 2: viewEvidence(); break;
            case 3: searchEvidence(); break;
            case 4: updateEvidence(); break;
            case 5: deleteEvidence(); break;
            case 0: break;
            default: printf("  Invalid choice.\n");
        }
    } while (choice != 0);
}

/* ---------------- Case statistics ---------------- */
void showCaseStatistics(void)
{
    int i, open = 0, under = 0, closed = 0;
    for (i = 0; i < caseCount; i++) {
        if (cases[i].status == 0) open++;
        else if (cases[i].status == 1) under++;
        else closed++;
    }
    printf("\n====== CASE STATISTICS ======\n");
    printf("  Total cases          : %d\n", caseCount);
    printf("  Open                 : %d\n", open);
    printf("  Under Investigation  : %d\n", under);
    printf("  Closed               : %d\n", closed);
    printf("  Suspects / Evidence  : %d / %d\n", suspectCount, evidenceCount);
}

/* ---------------- Bubble sort ----------------
   Compare neighbours and swap them if they are in the wrong order. */
void sortCasesById(void)
{
    int i, j;
    Case temp;
    for (i = 0; i < caseCount - 1; i++)
        for (j = 0; j < caseCount - i - 1; j++)
            if (cases[j].id > cases[j + 1].id) {
                temp = cases[j];
                cases[j] = cases[j + 1];
                cases[j + 1] = temp;
            }
}

void sortCasesByStatus(void)
{
    int i, j;
    Case temp;
    for (i = 0; i < caseCount - 1; i++)
        for (j = 0; j < caseCount - i - 1; j++)
            if (cases[j].status > cases[j + 1].status) {
                temp = cases[j];
                cases[j] = cases[j + 1];
                cases[j + 1] = temp;
            }
}

void sortCasesByTitle(void)
{
    int i, j;
    Case temp;
    for (i = 0; i < caseCount - 1; i++)
        for (j = 0; j < caseCount - i - 1; j++)
            if (strcmp(cases[j].title, cases[j + 1].title) > 0) {
                temp = cases[j];
                cases[j] = cases[j + 1];
                cases[j + 1] = temp;
            }
}

void sortSuspectsByName(void)
{
    int i, j;
    Suspect temp;
    for (i = 0; i < suspectCount - 1; i++)
        for (j = 0; j < suspectCount - i - 1; j++)
            if (strcmp(suspects[j].name, suspects[j + 1].name) > 0) {
                temp = suspects[j];
                suspects[j] = suspects[j + 1];
                suspects[j + 1] = temp;
            }
}

void sortSuspectsByRiskDesc(void)
{
    int i, j;
    Suspect temp;
    for (i = 0; i < suspectCount - 1; i++)
        for (j = 0; j < suspectCount - i - 1; j++)
            if (suspects[j].riskLevel < suspects[j + 1].riskLevel) {
                temp = suspects[j];
                suspects[j] = suspects[j + 1];
                suspects[j + 1] = temp;
            }
}

void sortSuspectsByEvidenceCountDesc(void)
{
    int i, j;
    Suspect temp;
    for (i = 0; i < suspectCount - 1; i++)
        for (j = 0; j < suspectCount - i - 1; j++)
            if (countEvidenceForCase(suspects[j].caseId) < countEvidenceForCase(suspects[j + 1].caseId)) {
                temp = suspects[j];
                suspects[j] = suspects[j + 1];
                suspects[j + 1] = temp;
            }
}

void sortEvidenceByDate(void)
{
    int i, j;
    Evidence temp;
    for (i = 0; i < evidenceCount - 1; i++)
        for (j = 0; j < evidenceCount - i - 1; j++)
            if (dateToComparable(evidences[j].collectionDate) > dateToComparable(evidences[j + 1].collectionDate)) {
                temp = evidences[j];
                evidences[j] = evidences[j + 1];
                evidences[j + 1] = temp;
            }
}

void sortRecords(void)
{
    int choice;
    printf("\n--- SORT ---\n");
    printf("1. Cases by ID\n");
    printf("2. Cases by status\n");
    printf("3. Cases by title (A-Z)\n");
    printf("4. Suspects by name (A-Z)\n");
    printf("5. Suspects by risk level (High to Low)\n");
    printf("6. Suspects by evidence count (High to Low)\n");
    printf("7. Evidence by collection date (Oldest to Newest)\n");
    printf("0. Back\n");
    choice = readInt("Choice: ");
    switch (choice) {
        case 1: sortCasesById(); saveRecords(); viewCases(); break;
        case 2: sortCasesByStatus(); saveRecords(); viewCases(); break;
        case 3: sortCasesByTitle(); saveRecords(); viewCases(); break;
        case 4: sortSuspectsByName(); saveRecords(); viewSuspects(); break;
        case 5: sortSuspectsByRiskDesc(); saveRecords(); viewSuspects(); break;
        case 6: sortSuspectsByEvidenceCountDesc(); saveRecords(); viewSuspects(); break;
        case 7: sortEvidenceByDate(); saveRecords(); viewEvidence(); break;
        case 0: break;
        default: printf("  Invalid choice.\n");
    }
}

/* ---------------- Main menu ---------------- */
int main(void)
{
    int choice;
    loadRecords();
    printf("=== DIGITAL CRIME INVESTIGATION SYSTEM ===\n");
    do {
        printf("\n========== MAIN MENU ==========\n");
        printf("1. Case management\n");
        printf("2. Suspect management\n");
        printf("3. Investigator management\n");
        printf("4. Digital evidence\n");
        printf("5. Case statistics\n");
        printf("6. Sort records\n");
        printf("7. Investigator profile\n");
        printf("0. Save and exit\n");
        choice = readInt("Choice: ");
        switch (choice) {
            case 1: caseMenu(); break;
            case 2: suspectMenu(); break;
            case 3: investigatorMenu(); break;
            case 4: evidenceMenu(); break;
            case 5: showCaseStatistics(); break;
            case 6: sortRecords(); break;
            case 7: viewInvestigatorProfile(); break;
            case 0: saveRecords(); printf("Records saved. Goodbye!\n"); break;
            default: printf("Invalid choice, try again.\n");
        }
    } while (choice != 0);
    return 0;
}