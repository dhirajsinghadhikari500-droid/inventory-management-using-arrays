#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ITEMS 100
#define MAX_UNDO 50
#define MAX_ORDERS 20
#define FILE_NAME "inventory.csv"

typedef struct {
    int id;
    char name[40];
    int qty;
    float price;
    int reorder;
} Item;

typedef struct {
    char action;
    int index;
    Item item;
} Undo;

typedef struct {
    int itemId;
    int qty;
} Order;

Item items[MAX_ITEMS];
int count = 0;

Undo undoStack[MAX_UNDO];
int undoTop = 0;

Order orders[MAX_ORDERS];
int qFront = 0, qSize = 0;

void save(void);

int find(int id) {
    for (int i = 0; i < count; i++)
        if (items[i].id == id)
            return i;
    return -1;
}

void insertAt(int pos, Item it) {
    for (int i = count; i > pos; i--)
        items[i] = items[i - 1];
    items[pos] = it;
    count++;
}

void deleteAt(int pos) {
    for (int i = pos; i < count - 1; i++)
        items[i] = items[i + 1];
    count--;
}

void pushUndo(char action, int index, Item it) {
    if (undoTop == MAX_UNDO) {
        memmove(undoStack, undoStack + 1, (MAX_UNDO - 1) * sizeof(Undo));
        undoTop--;
    }
    undoStack[undoTop].action = action;
    undoStack[undoTop].index = index;
    undoStack[undoTop].item = it;
    undoTop++;
}

void undo(void) {
    if (undoTop == 0) {
        printf("Nothing to undo.\n");
        return;
    }
    Undo u = undoStack[--undoTop];
    if (u.action == 'A') {
        int pos = find(u.item.id);
        if (pos >= 0)
            deleteAt(pos);
    } else if (u.action == 'R') {
        insertAt(u.index, u.item);
    } else {
        int pos = find(u.item.id);
        if (pos >= 0)
            items[pos].qty = u.item.qty;
    }
    printf("Last action undone.\n");
}

void enqueue(int itemId, int qty) {
    if (qSize == MAX_ORDERS) {
        printf("Order queue is full. Process some orders first.\n");
        return;
    }
    int rear = (qFront + qSize) % MAX_ORDERS;
    orders[rear].itemId = itemId;
    orders[rear].qty = qty;
    qSize++;
    printf("Order added to queue.\n");
}

void processOrder(void) {
    if (qSize == 0) {
        printf("No pending orders.\n");
        return;
    }
    Order o = orders[qFront];
    qFront = (qFront + 1) % MAX_ORDERS;
    qSize--;

    int pos = find(o.itemId);
    if (pos < 0) {
        printf("Order rejected: item no longer exists.\n");
    } else if (items[pos].qty < o.qty) {
        printf("Order rejected: only %d in stock.\n", items[pos].qty);
    } else {
        pushUndo('S', pos, items[pos]);
        items[pos].qty -= o.qty;
        printf("Order done. %s now has %d left.\n", items[pos].name, items[pos].qty);
    }
}

void printHeader(void) {
    printf("\n%-6s %-25s %5s %9s %8s\n", "ID", "Name", "Qty", "Price", "Reorder");
}

void printItem(Item it) {
    printf("%-6d %-25s %5d %9.2f %8d%s\n", it.id, it.name, it.qty, it.price, it.reorder,
           it.qty <= it.reorder ? "  LOW" : "");
}

void showAll(void) {
    if (count == 0) {
        printf("No items.\n");
        return;
    }
    printHeader();
    for (int i = 0; i < count; i++)
        printItem(items[i]);
}

int compare(Item a, Item b, int key) {
    if (key == 1)
        return a.id - b.id;
    if (key == 2)
        return strcmp(a.name, b.name);
    if (key == 3)
        return a.qty - b.qty;
    return (a.price > b.price) - (a.price < b.price);
}

void showSorted(int key) {
    if (count == 0) {
        printf("No items.\n");
        return;
    }
    Item temp[MAX_ITEMS];
    for (int i = 0; i < count; i++)
        temp[i] = items[i];

    for (int i = 1; i < count; i++) {
        Item cur = temp[i];
        int j = i - 1;
        while (j >= 0 && compare(temp[j], cur, key) > 0) {
            temp[j + 1] = temp[j];
            j--;
        }
        temp[j + 1] = cur;
    }

    printHeader();
    for (int i = 0; i < count; i++)
        printItem(temp[i]);
}

void lowStock(void) {
    int found = 0;
    for (int i = 0; i < count; i++) {
        if (items[i].qty <= items[i].reorder) {
            if (!found)
                printHeader();
            printItem(items[i]);
            found = 1;
        }
    }
    if (!found)
        printf("No items are low on stock.\n");
}

void save(void) {
    FILE *f = fopen(FILE_NAME, "w");
    if (!f) {
        printf("Could not save file.\n");
        return;
    }
    for (int i = 0; i < count; i++)
        fprintf(f, "%d,%s,%d,%.2f,%d\n", items[i].id, items[i].name, items[i].qty,
                items[i].price, items[i].reorder);
    fclose(f);
    printf("Data saved.\n");
}

int load(void) {
    FILE *f = fopen(FILE_NAME, "r");
    if (!f)
        return 0;
    char line[200];
    while (count < MAX_ITEMS && fgets(line, sizeof line, f)) {
        Item it;
        if (sscanf(line, "%d,%39[^,],%d,%f,%d", &it.id, it.name, &it.qty, &it.price, &it.reorder) == 5
            && it.id > 0 && it.qty >= 0 && it.price >= 0 && it.reorder >= 0 && find(it.id) < 0)
            items[count++] = it;
    }
    fclose(f);
    return 1;
}

int readInt(const char *msg) {
    char buf[50];
    int x;
    while (1) {
        printf("%s", msg);
        if (!fgets(buf, sizeof buf, stdin)) {
            save();
            exit(0);
        }
        if (sscanf(buf, "%d", &x) == 1)
            return x;
        printf("Please enter a number.\n");
    }
}

float readFloat(const char *msg) {
    char buf[50];
    float x;
    while (1) {
        printf("%s", msg);
        if (!fgets(buf, sizeof buf, stdin)) {
            save();
            exit(0);
        }
        if (sscanf(buf, "%f", &x) == 1)
            return x;
        printf("Please enter a number.\n");
    }
}

void readName(char *name) {
    printf("Name: ");
    if (!fgets(name, 40, stdin)) {
        save();
        exit(0);
    }
    name[strcspn(name, "\n")] = '\0';
    for (int i = 0; name[i]; i++)
        if (name[i] == ',')
            name[i] = ' ';
}

void addMenu(void) {
    if (count == MAX_ITEMS) {
        printf("Inventory is full (%d items).\n", MAX_ITEMS);
        return;
    }
    Item it;
    it.id = readInt("ID: ");
    if (it.id <= 0 || find(it.id) >= 0) {
        printf("ID must be positive and not already used.\n");
        return;
    }
    readName(it.name);
    if (strlen(it.name) == 0) {
        printf("Name cannot be empty.\n");
        return;
    }
    it.qty = readInt("Quantity: ");
    it.price = readFloat("Price: ");
    it.reorder = readInt("Reorder level: ");
    if (it.qty < 0 || it.price < 0 || it.reorder < 0) {
        printf("Values cannot be negative.\n");
        return;
    }
    items[count] = it;
    pushUndo('A', count, it);
    count++;
    printf("Item added.\n");
}

void removeMenu(void) {
    int pos = find(readInt("ID to remove: "));
    if (pos < 0) {
        printf("Item not found.\n");
        return;
    }
    pushUndo('R', pos, items[pos]);
    deleteAt(pos);
    printf("Item removed.\n");
}

void stockMenu(void) {
    int pos = find(readInt("ID: "));
    if (pos < 0) {
        printf("Item not found.\n");
        return;
    }
    int change = readInt("Change in stock (+ add, - remove): ");
    if (items[pos].qty + change < 0) {
        printf("Not enough stock.\n");
        return;
    }
    pushUndo('S', pos, items[pos]);
    items[pos].qty += change;
    printf("%s now has %d in stock.\n", items[pos].name, items[pos].qty);
}

void searchMenu(void) {
    int pos = find(readInt("ID: "));
    if (pos < 0) {
        printf("Item not found.\n");
        return;
    }
    printHeader();
    printItem(items[pos]);
}

void sortMenu(void) {
    printf("1. ID  2. Name  3. Quantity  4. Price\n");
    int key = readInt("Sort by: ");
    if (key < 1 || key > 4) {
        printf("Invalid choice.\n");
        return;
    }
    showSorted(key);
}

void orderMenu(void) {
    int id = readInt("Item ID: ");
    int qty = readInt("Quantity: ");
    if (find(id) < 0 || qty <= 0) {
        printf("Invalid item or quantity.\n");
        return;
    }
    enqueue(id, qty);
}

int main(void) {
    if (!load()) {
        Item s[] = {
            {101, "Steel Bolt", 250, 0.45, 100},
            {102, "Copper Wire", 18, 85.00, 20},
            {103, "LED Bulb", 60, 120.00, 25},
            {104, "Safety Helmet", 8, 450.00, 10},
            {105, "Notebook", 300, 45.00, 100},
        };
        for (int i = 0; i < 5; i++)
            items[count++] = s[i];
        printf("No saved file found, sample items loaded.\n");
    }

    int choice;
    do {
        printf("\n===== INVENTORY MANAGEMENT SYSTEM USING ARRAYS =====\n");
        printf("1. Add item\n2. Remove item\n3. Update stock\n4. Search by ID\n");
        printf("5. Show all items\n6. Sort items\n7. Low stock items\n");
        printf("8. Place order\n9. Process next order\n10. Undo last action\n0. Save and exit\n");
        choice = readInt("Choice: ");
        switch (choice) {
            case 1: addMenu(); break;
            case 2: removeMenu(); break;
            case 3: stockMenu(); break;
            case 4: searchMenu(); break;
            case 5: showAll(); break;
            case 6: sortMenu(); break;
            case 7: lowStock(); break;
            case 8: orderMenu(); break;
            case 9: processOrder(); break;
            case 10: undo(); break;
            case 0: break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);

    save();
    return 0;
}
