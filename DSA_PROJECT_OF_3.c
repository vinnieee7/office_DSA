/* ======================== ORGANISATIONAL HIERARCHY ======================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --------------------------- SYMBOLIC CONSTANTS --------------------------- */
#define NAME_MAX_LEN   96
#define DESIGN_MAX_LEN 64
#define DEPT_MAX_LEN   64

/* ------------------------------- DATA TYPES ------------------------------- */

typedef struct Employee Employee;

typedef struct ChildNode {
    Employee *emp;
    struct ChildNode *next;
} ChildNode;

struct Employee {
    int id;
    char name[NAME_MAX_LEN];
    char designation[DESIGN_MAX_LEN];
    char department[DEPT_MAX_LEN];

    Employee *parent;
    ChildNode *children;
};

/* ---------------------------- GLOBAL VARIABLES ---------------------------- */

Employee *g_root = NULL;

/* ------------------------- INPUT HELPER FUNCTIONS ------------------------- */

// Read integer safely
int read_int(const char *prompt) {
    int x;
    printf("%s", prompt);
    scanf("%d", &x);
    getchar();
    return x;
}

// Read a line of text (keeps spaces)
void read_line(const char *prompt, char *text) {
    printf("%s", prompt);
    scanf(" %[^\n]", text);
}

/* ------------------- FIND EMPLOYEE (RECURSIVE FUNCTION) ------------------- */

Employee* find_employee(Employee *root, int id) {
    ChildNode *c;
    if (root == NULL) return NULL;
    if (root->id == id) return root;

    c = root->children;
    while (c) {
        Employee *found = find_employee(c->emp, id);
        if (found != NULL) return found;
        c = c->next;
    }
    return NULL;
}

/* -------------------- APPEND / REMOVE & LINK EMPLOYEES -------------------- */

// Create a new employee node
Employee* create_employee(int id, const char *name, const char *designation, const char *department) {

    Employee *e = (Employee*) malloc(sizeof(Employee));
    if (!e) {
        printf("Memory allocation failed!\n");
        exit(1);
    }

    // Copy details safely
    strcpy(e->name, name);
    strcpy(e->designation, designation);
    strcpy(e->department, department);

    e->id = id;
    e->parent = NULL;
    e->children = NULL;
    return e;
}

// Add a child (employee) under a parent (manager)
void append_child(Employee *parent, Employee *child) {
    if (!parent || !child) return;

    ChildNode *node = (ChildNode*) malloc(sizeof(ChildNode));
    if (!node) {
        printf("Memory allocation failed!\n");
        exit(1);
    }

    node->emp = child;
    node->next = parent->children;   // add at beginning
    parent->children = node;
    child->parent = parent;
}

// Remove a child from a parent’s list
void remove_child(Employee *parent, Employee *child) {
    if (!parent || !child) return;

    ChildNode *cur = parent->children, *prev = NULL;

    while (cur) {
        if (cur->emp == child) {
            if (prev) prev->next = cur->next;
            else parent->children = cur->next;

            free(cur);
            child->parent = NULL;
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

/* -------------- CHECK IF EMPLOYEE UNDER ANOTHER (RECURSION) --------------- */

// Return 1 if 'candidate' is in the subtree of 'ancestor'.
int is_descendant(Employee *ancestor, Employee *candidate) {
    ChildNode *c;
    if (!ancestor || !candidate) return 0;
    c = ancestor->children;
    while (c) {
        if (c->emp == candidate) return 1;
        if (is_descendant(c->emp, candidate)) return 1;
        c = c->next;
    }
    return 0;
}

/* ------------------------ MAIN EMPLOYEE OPERATIONS ------------------------ */

// ---> CREATE ROOT EMPLOYEE (LEAD MANAGER)
int create_root(int id, const char *name, const char *designation, const char *department) {

    if (g_root) {
        printf("Root already exists.\n");
        return -1;
    }

    if (find_employee(g_root, id)) {
        printf("ID already exists.\n");
        return -1;
    }

    g_root = create_employee(id, name, designation, department);
    return 0;
}

// ---> ADD NEW EMPLOYEE UNDER GIVEN MANAGER
int add_employee(int id, const char *name, const char *designation, const char *department, int manager_id) {

    if (!g_root) {
        printf("Root not initialized.\n");
        return -1;
    }

    if (find_employee(g_root, id)) {
        printf("ID %d already exists.\n", id);
        return -1;
    }

    Employee *mgr = find_employee(g_root, manager_id);
    if (!mgr) {
        printf("Manager ID %d not found.\n", manager_id);
        return -1;
    }

    append_child(mgr, create_employee(id, name, designation, department));
    return 0;
}

// ---> MOVE EMPLOYEE UNDER DIFFERENT MANAGER
int move_employee(int emp_id, int new_mgr_id) {
    if (!g_root) {
        printf("Root not initialized.\n");
        return -1;
    }

    Employee *e = find_employee(g_root, emp_id);
    Employee *m = find_employee(g_root, new_mgr_id);

    if (!e || !m) {
        printf("Invalid IDs for move.\n");
        return -1;
    }

    if (e == m || !e->parent) {
        printf("Invalid move: cannot move root or self.\n");
        return -1;
    }

    if (is_descendant(e, m)) {
        printf("Invalid move: new manager is below employee.\n");
        return -1;
    }

    remove_child(e->parent, e);
    append_child(m, e);
    return 0;
}

// ---> DELETE EMPLOYEE & MOVE THEIR SUBORDINATES UP ONE LEVEL
int delete_employee(int emp_id) {
    if (!g_root) {
        printf("Root not initialized.\n");
        return -1;
    }

    Employee *e = find_employee(g_root, emp_id);
    if (!e) {
        printf("Employee ID %d not found.\n", emp_id);
        return -1;
    }

    if (e == g_root) {
        printf("Cannot delete the root.\n");
        return -1;
    }

    Employee *p = e->parent;
    while (e->children) {
        ChildNode *cn = e->children;
        e->children = cn->next;
        append_child(p, cn->emp);
        free(cn);
    }

    remove_child(p, e);
    free(e);
    return 0;
}

// ---> DISPLAY HIERARCHY (PREORDER TRAVERSAL)
void display_hierarchy(Employee *root, int depth) {
    if (!root) return;

    for (int i = 0; i < depth; ++i)
        printf("  "); // indent for hierarchy levels

    printf("%d | %s | %s | %s\n",
           root->id, root->name, root->designation, root->department);

    for (ChildNode *c = root->children; c; c = c->next)
        display_hierarchy(c->emp, depth + 1);
}

// ---> DISPLAY WHOLE ORGANISATION
void display_org(void) {
    if (!g_root)
        printf("[Organization is empty]\n");
    else
        display_hierarchy(g_root, 0);
}

/* ----------------------- FREE / CLEAR ALL EMPLOYEES ----------------------- */

// FREE ALL CHILD NODES UNDER GIVEN EMPLOYEE
void free_children(ChildNode *head) {
    while (head) {
        ChildNode *temp = head;
        head = head->next;
        free(temp);
    }
}

// FREE ENTIRE EMPLOYEE TREE (RECURSION)
void free_tree(Employee *root) {
    if (root == NULL) return;

    for (ChildNode *c = root->children; c; c = c->next)
        free_tree(c->emp);  // free all sub-employees

    free_children(root->children);   // free child links
    free(root);                      // free the employee itself
}

// CLEAR COMPLETE ORGANISATION MEMORY
void free_all() {
    free_tree(g_root);
    g_root = NULL;
}

/* ==========================================================================
                               MAIN — SIMPLE MENU
   ========================================================================== */

void prompt_root_creation(void) {
    int id;
    char name[NAME_MAX_LEN], desig[DESIGN_MAX_LEN], dept[DEPT_MAX_LEN];

    printf("=== Initialize Root (Top-most Manager) ====\n");
    id = read_int("Enter root ID: ");
    read_line("Enter root Name: ", name);
    read_line("Enter root Designation: ", desig);
    read_line("Enter root Department: ", dept);

    if (create_root(id, name, desig, dept) == 0)
        printf("Root created.\n\n");
    else {
        printf("Root creation failed. Exiting.\n");
        exit(1);
    }
}

void menu_add(void) {
    int id, mgr;
    char name[NAME_MAX_LEN], desig[DESIGN_MAX_LEN], dept[DEPT_MAX_LEN];

    id = read_int("New Employee ID: ");
    read_line("Name: ", name);
    read_line("Designation: ", desig);
    read_line("Department: ", dept);
    mgr = read_int("Manager ID: ");

    if (add_employee(id, name, desig, dept, mgr) == 0)
        printf("Added.\n");
    else
        printf("Add failed.\n");
}

void menu_delete(void) {
    int id = read_int("Employee ID to delete: ");
    if (delete_employee(id) == 0) printf("Deleted.\n");
    else printf("Delete failed.\n");
}

void menu_move(void) {
    int emp = read_int("Employee ID to move: ");
    int mgr = read_int("New Manager ID: ");
    if (move_employee(emp, mgr) == 0) printf("Moved.\n");
    else printf("Move failed.\n");
}

void print_menu(void) {
    printf("\n============ Organization Menu ============\n");
    printf("1) Add employee\n");
    printf("2) Delete employee (reassign children upward)\n");
    printf("3) Move employee under new manager\n");
    printf("4) Display hierarchy\n");
    printf("5) Exit\n");
}

int main(void) {
    int choice;
    if (!g_root) {
        prompt_root_creation();
    }

    while (1) {
        print_menu();
        choice = read_int("Choose: ");
        if (choice == 1) menu_add();
        else if (choice == 2) menu_delete();
        else if (choice == 3) menu_move();
        else if (choice == 4) display_org();
        else if (choice == 5) {
            printf("Exiting...\n");
            free_all();
            return 0;
        } else {
            printf("Invalid choice.\n");
        }
    }
}