#include <stdio.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME_LEN 64
#define MAX_DEPT_LEN 64
#define MAX_DATE_LEN 20
#define MAX_NOTE_LEN 256

typedef struct {
    int log_id;
    int mentor_id;
    char date[MAX_DATE_LEN];
    char notes[MAX_NOTE_LEN];
} MeetingLog;

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char department[MAX_DEPT_LEN];
    int mentor_id; /* -1 if unallocated */
    MeetingLog *logs;
    int log_count;
    int log_capacity;
} Student;

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char department[MAX_DEPT_LEN];
    int capacity;
    int mentee_count;
    int *mentee_ids;
} Mentor;

typedef struct {
    Mentor *mentors;
    int mentor_count;
    int mentor_capacity;

    Student *students;
    int student_count;
    int student_capacity;

    int next_log_id;
} AllocationSystem;

/* ---------- Utility & Input Helpers ---------- */

static void safe_strcpy(char *dst, const char *src, size_t dst_size) {
    if (dst_size == 0) {
        return;
    }
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
}

static int str_icontains(const char *haystack, const char *needle) {
    size_t i, j;
    if (!needle || needle[0] == '\0') {
        return 1;
    }
    for (i = 0; haystack[i] != '\0'; i++) {
        for (j = 0; needle[j] != '\0'; j++) {
            if (haystack[i + j] == '\0') {
                return 0;
            }
            if (tolower((unsigned char)haystack[i + j]) !=
                tolower((unsigned char)needle[j])) {
                break;
            }
        }
        if (needle[j] == '\0') {
            return 1;
        }
    }
    return 0;
}

static void read_line(const char *prompt, char *buf, size_t size) {
    size_t len;
    printf("%s", prompt);
    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
}

static int read_int(const char *prompt, int *out_val) {
    char buf[64];
    char *endptr;
    long val;
    read_line(prompt, buf, sizeof(buf));
    if (buf[0] == '\0') {
        return 0;
    }
    val = strtol(buf, &endptr, 10);
    while (*endptr != '\0' && isspace((unsigned char)*endptr)) {
        endptr++;
    }
    if (*endptr != '\0') {
        return 0;
    }
    *out_val = (int)val;
    return 1;
}

/* ---------- Lifecycle Management ---------- */

void init_system(AllocationSystem *sys) {
    sys->mentors = NULL;
    sys->mentor_count = 0;
    sys->mentor_capacity = 0;

    sys->students = NULL;
    sys->student_count = 0;
    sys->student_capacity = 0;

    sys->next_log_id = 1;
}

void free_system(AllocationSystem *sys) {
    int i;
    for (i = 0; i < sys->mentor_count; i++) {
        free(sys->mentors[i].mentee_ids);
    }
    free(sys->mentors);

    for (i = 0; i < sys->student_count; i++) {
        free(sys->students[i].logs);
    }
    free(sys->students);

    init_system(sys);
}

/* ---------- Lookup Helpers ---------- */

Mentor *find_mentor_by_id(AllocationSystem *sys, int mentor_id) {
    int i;
    for (i = 0; i < sys->mentor_count; i++) {
        if (sys->mentors[i].id == mentor_id) {
            return &sys->mentors[i];
        }
    }
    return NULL;
}

Student *find_student_by_id(AllocationSystem *sys, int student_id) {
    int i;
    for (i = 0; i < sys->student_count; i++) {
        if (sys->students[i].id == student_id) {
            return &sys->students[i];
        }
    }
    return NULL;
}

/* ---------- Core Operations ---------- */

int add_mentor(AllocationSystem *sys, int id, const char *name,
               const char *department, int capacity) {
    Mentor *m;
    if (id <= 0 || capacity <= 0 || !name || name[0] == '\0') {
        printf("Error: Invalid mentor ID, name, or capacity.\n");
        return 0;
    }
    if (find_mentor_by_id(sys, id) != NULL) {
        printf("Error: Mentor with ID %d already exists.\n", id);
        return 0;
    }

    if (sys->mentor_count == sys->mentor_capacity) {
        int new_cap = (sys->mentor_capacity == 0) ? 4 : sys->mentor_capacity * 2;
        Mentor *tmp = realloc(sys->mentors, (size_t)new_cap * sizeof(Mentor));
        if (!tmp) {
            printf("Error: Memory allocation failed for mentors.\n");
            return 0;
        }
        sys->mentors = tmp;
        sys->mentor_capacity = new_cap;
    }

    m = &sys->mentors[sys->mentor_count];
    m->id = id;
    safe_strcpy(m->name, name, sizeof(m->name));
    safe_strcpy(m->department, department ? department : "General",
                sizeof(m->department));
    m->capacity = capacity;
    m->mentee_count = 0;
    m->mentee_ids = malloc((size_t)capacity * sizeof(int));
    if (!m->mentee_ids) {
        printf("Error: Memory allocation failed for mentor's mentee list.\n");
        return 0;
    }

    sys->mentor_count++;
    return 1;
}

int add_student(AllocationSystem *sys, int id, const char *name,
                const char *department) {
    Student *s;
    if (id <= 0 || !name || name[0] == '\0') {
        printf("Error: Invalid student ID or name.\n");
        return 0;
    }
    if (find_student_by_id(sys, id) != NULL) {
        printf("Error: Student with ID %d already exists.\n", id);
        return 0;
    }

    if (sys->student_count == sys->student_capacity) {
        int new_cap = (sys->student_capacity == 0) ? 8 : sys->student_capacity * 2;
        Student *tmp = realloc(sys->students, (size_t)new_cap * sizeof(Student));
        if (!tmp) {
            printf("Error: Memory allocation failed for students.\n");
            return 0;
        }
        sys->students = tmp;
        sys->student_capacity = new_cap;
    }

    s = &sys->students[sys->student_count];
    s->id = id;
    safe_strcpy(s->name, name, sizeof(s->name));
    safe_strcpy(s->department, department ? department : "General",
                sizeof(s->department));
    s->mentor_id = -1;
    s->logs = NULL;
    s->log_count = 0;
    s->log_capacity = 0;

    sys->student_count++;
    return 1;
}

static int append_meeting_log(AllocationSystem *sys, Student *s, int mentor_id,
                              const char *date, const char *notes) {
    MeetingLog *entry;
    if (!s || !date || date[0] == '\0' || !notes || notes[0] == '\0') {
        return 0;
    }

    if (s->log_count == s->log_capacity) {
        int new_cap = (s->log_capacity == 0) ? 4 : s->log_capacity * 2;
        MeetingLog *tmp = realloc(s->logs, (size_t)new_cap * sizeof(MeetingLog));
        if (!tmp) {
            printf("Error: Memory allocation failed for meeting logs.\n");
            return 0;
        }
        s->logs = tmp;
        s->log_capacity = new_cap;
    }

    entry = &s->logs[s->log_count];
    entry->log_id = sys->next_log_id++;
    entry->mentor_id = mentor_id;
    safe_strcpy(entry->date, date, sizeof(entry->date));
    safe_strcpy(entry->notes, notes, sizeof(entry->notes));
    s->log_count++;
    return 1;
}

int add_meeting_log(AllocationSystem *sys, int student_id, const char *date,
                    const char *notes) {
    Student *s = find_student_by_id(sys, student_id);
    if (!s) {
        printf("Error: Student ID %d not found.\n", student_id);
        return 0;
    }
    if (s->mentor_id == -1) {
        printf("Error: Student '%s' (ID %d) is not allocated to a mentor yet.\n",
               s->name, s->id);
        return 0;
    }
    return append_meeting_log(sys, s, s->mentor_id, date, notes);
}

/*
 * Selects an eligible mentor with remaining capacity and the fewest current
 * mentees so that students are distributed evenly across mentors.
 */
static Mentor *pick_least_loaded_mentor(AllocationSystem *sys) {
    int i;
    Mentor *best = NULL;
    for (i = 0; i < sys->mentor_count; i++) {
        Mentor *m = &sys->mentors[i];
        if (m->mentee_count >= m->capacity) {
            continue;
        }
        if (best == NULL || m->mentee_count < best->mentee_count) {
            best = m;
        }
    }
    return best;
}

int allocate_students_evenly(AllocationSystem *sys) {
    int i;
    int allocated = 0;
    int unallocated_remaining = 0;

    if (sys->mentor_count == 0) {
        printf("No mentors available for allocation.\n");
        return 0;
    }

    for (i = 0; i < sys->student_count; i++) {
        Student *s = &sys->students[i];
        Mentor *target;
        if (s->mentor_id != -1) {
            continue;
        }
        target = pick_least_loaded_mentor(sys);
        if (!target) {
            unallocated_remaining++;
            continue;
        }
        target->mentee_ids[target->mentee_count++] = s->id;
        s->mentor_id = target->id;
        allocated++;
        printf("Allocated Student %d (%s) -> Mentor %d (%s) [Load: %d/%d]\n",
               s->id, s->name, target->id, target->name,
               target->mentee_count, target->capacity);
    }

    if (allocated == 0 && unallocated_remaining == 0) {
        printf("All students are already allocated.\n");
    } else if (unallocated_remaining > 0) {
        printf("Warning: %d student(s) could not be allocated (all mentors at full capacity).\n",
               unallocated_remaining);
    }
    return allocated;
}

static void print_mentor_details(AllocationSystem *sys, const Mentor *m) {
    int i;
    printf("Mentor ID: %d | Name: %s | Dept: %s | Load: %d/%d\n",
           m->id, m->name, m->department, m->mentee_count, m->capacity);
    if (m->mentee_count == 0) {
        printf("  Assigned Mentees: (none)\n");
        return;
    }
    printf("  Assigned Mentees:\n");
    for (i = 0; i < m->mentee_count; i++) {
        Student *s = find_student_by_id(sys, m->mentee_ids[i]);
        if (s) {
            printf("    - ID %d: %s (%s) [Meeting logs: %d]\n",
                   s->id, s->name, s->department, s->log_count);
        }
    }
}

int search_mentors_by_id(AllocationSystem *sys, int mentor_id) {
    Mentor *m = find_mentor_by_id(sys, mentor_id);
    if (!m) {
        printf("No mentor found with ID %d.\n", mentor_id);
        return 0;
    }
    print_mentor_details(sys, m);
    return 1;
}

int search_mentors_by_query(AllocationSystem *sys, const char *query) {
    int i;
    int matches = 0;
    for (i = 0; i < sys->mentor_count; i++) {
        Mentor *m = &sys->mentors[i];
        if (str_icontains(m->name, query) || str_icontains(m->department, query)) {
            print_mentor_details(sys, m);
            matches++;
        }
    }
    if (matches == 0) {
        printf("No mentors matched '%s'.\n", query);
    }
    return matches;
}

static int remove_mentee_from_mentor(Mentor *m, int student_id) {
    int i;
    for (i = 0; i < m->mentee_count; i++) {
        if (m->mentee_ids[i] == student_id) {
            int j;
            for (j = i; j < m->mentee_count - 1; j++) {
                m->mentee_ids[j] = m->mentee_ids[j + 1];
            }
            m->mentee_count--;
            return 1;
        }
    }
    return 0;
}

/*
 * Moves a mentee from their current mentor (or unallocated state) to a target
 * mentor while preserving all meeting logs attached to the mentee and recording
 * the transfer in their meeting log history.
 */
int move_mentee_with_logs(AllocationSystem *sys, int student_id,
                          int target_mentor_id, const char *transfer_date,
                          const char *reason) {
    Student *s = find_student_by_id(sys, student_id);
    Mentor *target = find_mentor_by_id(sys, target_mentor_id);
    Mentor *old_mentor = NULL;
    char note[MAX_NOTE_LEN];

    if (!s) {
        printf("Error: Student ID %d not found.\n", student_id);
        return 0;
    }
    if (!target) {
        printf("Error: Target mentor ID %d not found.\n", target_mentor_id);
        return 0;
    }
    if (s->mentor_id == target_mentor_id) {
        printf("Student %d (%s) is already assigned to Mentor %d (%s).\n",
               s->id, s->name, target->id, target->name);
        return 0;
    }
    if (target->mentee_count >= target->capacity) {
        printf("Error: Target mentor %d (%s) is at full capacity (%d/%d).\n",
               target->id, target->name, target->mentee_count, target->capacity);
        return 0;
    }

    if (s->mentor_id != -1) {
        old_mentor = find_mentor_by_id(sys, s->mentor_id);
        if (old_mentor) {
            remove_mentee_from_mentor(old_mentor, s->id);
        }
    }

    target->mentee_ids[target->mentee_count++] = s->id;
    s->mentor_id = target->id;

    snprintf(note, sizeof(note), "Transferred from %s to Mentor %d (%s). Reason: %s",
             old_mentor ? old_mentor->name : "Unallocated",
             target->id, target->name,
             (reason && reason[0] != '\0') ? reason : "Reallocation");

    append_meeting_log(sys, s, target->id,
                       (transfer_date && transfer_date[0] != '\0')
                           ? transfer_date
                           : "N/A",
                       note);

    printf("Moved Student %d (%s) to Mentor %d (%s) with %d meeting log(s) preserved.\n",
           s->id, s->name, target->id, target->name, s->log_count);
    return 1;
}

void print_student_logs(AllocationSystem *sys, int student_id) {
    Student *s = find_student_by_id(sys, student_id);
    Mentor *m;
    int i;
    if (!s) {
        printf("Student ID %d not found.\n", student_id);
        return;
    }
    m = (s->mentor_id != -1) ? find_mentor_by_id(sys, s->mentor_id) : NULL;
    printf("\nStudent ID: %d | Name: %s | Dept: %s | Current Mentor: %s\n",
           s->id, s->name, s->department,
           m ? m->name : "Unallocated");
    if (s->log_count == 0) {
        printf("  No meeting logs recorded.\n");
        return;
    }
    printf("  Meeting Logs (%d):\n", s->log_count);
    for (i = 0; i < s->log_count; i++) {
        MeetingLog *log = &s->logs[i];
        Mentor *log_mentor = find_mentor_by_id(sys, log->mentor_id);
        printf("    #%d [%s] (Mentor %d - %s): %s\n",
               log->log_id, log->date, log->mentor_id,
               log_mentor ? log_mentor->name : "Unknown", log->notes);
    }
}

void print_summary(AllocationSystem *sys) {
    int i;
    int unallocated = 0;
    printf("\n=== Allocation Summary ===\n");
    if (sys->mentor_count == 0) {
        printf("No mentors registered.\n");
    } else {
        for (i = 0; i < sys->mentor_count; i++) {
            print_mentor_details(sys, &sys->mentors[i]);
        }
    }

    for (i = 0; i < sys->student_count; i++) {
        if (sys->students[i].mentor_id == -1) {
            if (unallocated == 0) {
                printf("Unallocated Students:\n");
            }
            printf("  - ID %d: %s (%s)\n",
                   sys->students[i].id,
                   sys->students[i].name,
                   sys->students[i].department);
            unallocated++;
        }
    }
    if (unallocated == 0 && sys->student_count > 0) {
        printf("All %d student(s) are allocated.\n", sys->student_count);
    }
}

static void load_sample_data(AllocationSystem *sys) {
    add_mentor(sys, 101, "Dr. Alice Morgan", "Computer Science", 3);
    add_mentor(sys, 102, "Prof. Brian Chen", "Data Science", 3);
    add_mentor(sys, 103, "Dr. Clara Patel", "Software Engineering", 2);

    add_student(sys, 1, "Liam Brooks", "Computer Science");
    add_student(sys, 2, "Maya Lin", "Data Science");
    add_student(sys, 3, "Noah Kim", "Computer Science");
    add_student(sys, 4, "Olivia Diaz", "Software Engineering");
    add_student(sys, 5, "Ethan Park", "Data Science");
    add_student(sys, 6, "Sophia Ross", "Computer Science");

    printf("Sample mentors and students loaded.\n");
}

/* ---------- Interactive Menu ---------- */

static void print_menu(void) {
    printf("\n--- Mentor-Mentee Allocation System ---\n");
    printf("1. Add Mentor (with capacity)\n");
    printf("2. Add Student (Mentee)\n");
    printf("3. Allocate Unallocated Students Evenly\n");
    printf("4. Search Mentors (by ID or Name/Dept)\n");
    printf("5. Add Meeting Log for Mentee\n");
    printf("6. Move Mentee to Another Mentor (with Meeting Logs)\n");
    printf("7. View Mentee Details & Meeting Logs\n");
    printf("8. Display Allocation Summary\n");
    printf("9. Load Sample Data\n");
    printf("0. Exit\n");
}

int main(void) {
    AllocationSystem sys;
    int choice;

    init_system(&sys);

    while (1) {
        print_menu();
        if (!read_int("Enter choice: ", &choice)) {
            if (feof(stdin)) {
                printf("\nEnd of input reached.\n");
                break;
            }
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        if (choice == 0) {
            break;
        }

        switch (choice) {
            case 1: {
                int id, cap;
                char name[MAX_NAME_LEN], dept[MAX_DEPT_LEN];
                if (!read_int("Mentor ID: ", &id)) {
                    printf("Invalid ID.\n");
                    break;
                }
                read_line("Mentor Name: ", name, sizeof(name));
                read_line("Department: ", dept, sizeof(dept));
                if (!read_int("Capacity: ", &cap)) {
                    printf("Invalid capacity.\n");
                    break;
                }
                if (add_mentor(&sys, id, name, dept, cap)) {
                    printf("Mentor added successfully.\n");
                }
                break;
            }
            case 2: {
                int id;
                char name[MAX_NAME_LEN], dept[MAX_DEPT_LEN];
                if (!read_int("Student ID: ", &id)) {
                    printf("Invalid ID.\n");
                    break;
                }
                read_line("Student Name: ", name, sizeof(name));
                read_line("Department: ", dept, sizeof(dept));
                if (add_student(&sys, id, name, dept)) {
                    printf("Student added successfully.\n");
                }
                break;
            }
            case 3:
                allocate_students_evenly(&sys);
                break;
            case 4: {
                int mode;
                if (!read_int("Search by (1 = ID, 2 = Name/Department): ", &mode)) {
                    printf("Invalid option.\n");
                    break;
                }
                if (mode == 1) {
                    int id;
                    if (!read_int("Enter Mentor ID: ", &id)) {
                        printf("Invalid ID.\n");
                        break;
                    }
                    search_mentors_by_id(&sys, id);
                } else if (mode == 2) {
                    char query[MAX_NAME_LEN];
                    read_line("Enter search text: ", query, sizeof(query));
                    search_mentors_by_query(&sys, query);
                } else {
                    printf("Invalid search mode.\n");
                }
                break;
            }
            case 5: {
                int student_id;
                char date[MAX_DATE_LEN], notes[MAX_NOTE_LEN];
                if (!read_int("Student ID: ", &student_id)) {
                    printf("Invalid ID.\n");
                    break;
                }
                read_line("Meeting Date (YYYY-MM-DD): ", date, sizeof(date));
                read_line("Meeting Notes: ", notes, sizeof(notes));
                if (add_meeting_log(&sys, student_id, date, notes)) {
                    printf("Meeting log added.\n");
                }
                break;
            }
            case 6: {
                int student_id, target_id;
                char date[MAX_DATE_LEN], reason[MAX_NOTE_LEN];
                if (!read_int("Student ID to move: ", &student_id)) {
                    printf("Invalid Student ID.\n");
                    break;
                }
                if (!read_int("Target Mentor ID: ", &target_id)) {
                    printf("Invalid Mentor ID.\n");
                    break;
                }
                read_line("Transfer Date (YYYY-MM-DD): ", date, sizeof(date));
                read_line("Reason for move: ", reason, sizeof(reason));
                move_mentee_with_logs(&sys, student_id, target_id, date, reason);
                break;
            }
            case 7: {
                int student_id;
                if (!read_int("Student ID: ", &student_id)) {
                    printf("Invalid ID.\n");
                    break;
                }
                print_student_logs(&sys, student_id);
                break;
            }
            case 8:
                print_summary(&sys);
                break;
            case 9:
                load_sample_data(&sys);
                break;
            default:
                printf("Unknown option. Try again.\n");
                break;
        }
    }

    free_system(&sys);
    printf("Goodbye.\n");
    return 0;
}