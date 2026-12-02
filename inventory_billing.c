/*
 * Inventory and Billing Management System
 * Student : BANAVATH DHANALAXMI
 * Roll No : 26AG1A66D3
 * Language: C (C11)
 *
 * Features: product management, persistent stock file, dynamic cart,
 *           invoice generation, and stock deduction after a successful bill.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <errno.h>

#define STOCK_FILE "products.txt"
#define INVOICE_FILE "invoices.txt"
#define MAX_NAME 80
#define MAX_LINE 256
#define MAX_INPUT 128
#define TAX_RATE 0.0 /* Change this value if tax is required, e.g. 0.05 for 5%. */

typedef struct {
    int id;
    char name[MAX_NAME];
    double price;
    int quantity;
} Product;

typedef struct {
    int productId;
    char productName[MAX_NAME];
    double unitPrice;
    int quantity;
    double lineTotal;
} BillItem;

typedef struct {
    BillItem *items;
    size_t count;
    size_t capacity;
} Cart;

static Product *products = NULL;
static size_t productCount = 0;
static size_t productCapacity = 0;

static void trimNewline(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) s[--n] = '\0';
}

static void readLine(const char *prompt, char *buffer, size_t size) {
    for (;;) {
        int ch;
        printf("%s", prompt);
        if (!fgets(buffer, (int)size, stdin)) {
            printf("\nInput stream closed. Exiting.\n");
            exit(EXIT_FAILURE);
        }
        if (strchr(buffer, '\n') == NULL) {
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("Input is too long. Please try again.\n");
            continue;
        }
        trimNewline(buffer);
        return;
    }
}

static int readInt(const char *prompt, int minValue, int maxValue) {
    char input[MAX_INPUT], *end;
    long value;
    for (;;) {
        readLine(prompt, input, sizeof input);
        errno = 0;
        value = strtol(input, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (input[0] != '\0' && *end == '\0' && errno == 0 &&
            value >= minValue && value <= maxValue) return (int)value;
        printf("Please enter a valid number between %d and %d.\n", minValue, maxValue);
    }
}

static double readDouble(const char *prompt, double minValue) {
    char input[MAX_INPUT], *end;
    double value;
    for (;;) {
        readLine(prompt, input, sizeof input);
        errno = 0;
        value = strtod(input, &end);
        while (isspace((unsigned char)*end)) end++;
        if (input[0] != '\0' && *end == '\0' && errno == 0 && value >= minValue) return value;
        printf("Please enter a valid amount (minimum %.2f).\n", minValue);
    }
}

static int ensureProductCapacity(size_t needed) {
    Product *temp;
    size_t newCapacity;
    if (needed <= productCapacity) return 1;
    newCapacity = productCapacity ? productCapacity * 2 : 8;
    while (newCapacity < needed) newCapacity *= 2;
    temp = (Product *)realloc(products, newCapacity * sizeof *products);
    if (!temp) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 0;
    }
    products = temp;
    productCapacity = newCapacity;
    return 1;
}

static int findProductIndex(int id) {
    size_t i;
    for (i = 0; i < productCount; i++) if (products[i].id == id) return (int)i;
    return -1;
}

static int saveProducts(void) {
    FILE *fp = fopen(STOCK_FILE, "w");
    size_t i;
    if (!fp) {
        perror("Unable to save stock file");
        return 0;
    }
    for (i = 0; i < productCount; i++) {
        if (fprintf(fp, "%d|%s|%.2f|%d\n", products[i].id, products[i].name,
                    products[i].price, products[i].quantity) < 0) {
            perror("Error writing stock file");
            fclose(fp);
            return 0;
        }
    }
    if (fclose(fp) != 0) {
        perror("Error closing stock file");
        return 0;
    }
    return 1;
}

static void loadProducts(void) {
    FILE *fp = fopen(STOCK_FILE, "r");
    char line[MAX_LINE], name[MAX_NAME];
    int id, quantity;
    double price;
    if (!fp) {
        if (errno != ENOENT) perror("Unable to open stock file");
        return;
    }
    while (fgets(line, sizeof line, fp)) {
        trimNewline(line);
        if (sscanf(line, "%d|%79[^|]|%lf|%d", &id, name, &price, &quantity) == 4 &&
            id > 0 && price >= 0.0 && quantity >= 0 && findProductIndex(id) < 0) {
            if (!ensureProductCapacity(productCount + 1)) break;
            products[productCount].id = id;
            snprintf(products[productCount].name, MAX_NAME, "%s", name);
            products[productCount].price = price;
            products[productCount].quantity = quantity;
            productCount++;
        }
    }
    fclose(fp);
}

static void printProductHeader(void) {
    printf("\n%-8s %-28s %12s %10s\n", "ID", "PRODUCT NAME", "PRICE (Rs.)", "STOCK");
    puts("--------------------------------------------------------------------------");
}

static void listProducts(void) {
    size_t i;
    if (productCount == 0) {
        printf("\nNo products found. Add products to begin.\n");
        return;
    }
    printProductHeader();
    for (i = 0; i < productCount; i++)
        printf("%-8d %-28.28s %12.2f %10d\n", products[i].id, products[i].name,
               products[i].price, products[i].quantity);
}

static void addProduct(void) {
    Product p;
    char prompt[80];
    p.id = readInt("Enter product ID: ", 1, 2147483647);
    if (findProductIndex(p.id) >= 0) {
        printf("A product with this ID already exists.\n");
        return;
    }
    readLine("Enter product name: ", p.name, sizeof p.name);
    if (p.name[0] == '\0' || strchr(p.name, '|')) {
        printf("Product name cannot be empty or contain '|'.\n");
        return;
    }
    p.price = readDouble("Enter unit price (Rs.): ", 0.01);
    snprintf(prompt, sizeof prompt, "Enter opening stock quantity: ");
    p.quantity = readInt(prompt, 0, 1000000000);
    if (!ensureProductCapacity(productCount + 1)) return;
    products[productCount++] = p;
    if (saveProducts()) printf("\nProduct added and stock file updated successfully.\n");
    else { productCount--; printf("Product was not added because the stock file could not be saved.\n"); }
}

static void updateProduct(void) {
    int id = readInt("Enter product ID to update: ", 1, 2147483647);
    int index = findProductIndex(id);
    Product old;
    if (index < 0) { printf("Product not found.\n"); return; }
    old = products[index];
    printf("Current product: %s | Rs. %.2f | Stock: %d\n", old.name, old.price, old.quantity);
    readLine("Enter new product name: ", products[index].name, sizeof products[index].name);
    if (products[index].name[0] == '\0' || strchr(products[index].name, '|')) {
        products[index] = old; printf("Invalid product name. Update cancelled.\n"); return;
    }
    products[index].price = readDouble("Enter new unit price (Rs.): ", 0.01);
    products[index].quantity = readInt("Enter revised stock quantity: ", 0, 1000000000);
    if (saveProducts()) printf("Product updated successfully.\n");
    else { products[index] = old; printf("Could not save changes; previous values restored in memory.\n"); }
}

static void deleteProduct(void) {
    int id = readInt("Enter product ID to delete: ", 1, 2147483647);
    int index = findProductIndex(id);
    size_t i;
    Product old;
    if (index < 0) { printf("Product not found.\n"); return; }
    old = products[index];
    for (i = (size_t)index; i + 1 < productCount; i++) products[i] = products[i + 1];
    productCount--;
    if (saveProducts()) printf("Product deleted successfully.\n");
    else {
        if (ensureProductCapacity(productCount + 1)) {
            for (i = productCount; i > (size_t)index; i--) products[i] = products[i - 1];
            products[index] = old; productCount++;
        }
        printf("Could not save deletion; product restored where possible.\n");
    }
}

static void searchProduct(void) {
    int id = readInt("Enter product ID to search: ", 1, 2147483647);
    int index = findProductIndex(id);
    if (index < 0) { printf("Product not found.\n"); return; }
    printProductHeader();
    printf("%-8d %-28.28s %12.2f %10d\n", products[index].id, products[index].name,
           products[index].price, products[index].quantity);
}

static void initCart(Cart *cart) { cart->items = NULL; cart->count = 0; cart->capacity = 0; }
static void freeCart(Cart *cart) { free(cart->items); initCart(cart); }

static int addCartItem(Cart *cart, const Product *p, int quantity) {
    BillItem *temp;
    size_t i, newCapacity;
    for (i = 0; i < cart->count; i++) {
        if (cart->items[i].productId == p->id) {
            cart->items[i].quantity += quantity;
            cart->items[i].lineTotal = cart->items[i].unitPrice * cart->items[i].quantity;
            return 1;
        }
    }
    if (cart->count == cart->capacity) {
        newCapacity = cart->capacity ? cart->capacity * 2 : 4;
        temp = (BillItem *)realloc(cart->items, newCapacity * sizeof *cart->items);
        if (!temp) return 0;
        cart->items = temp; cart->capacity = newCapacity;
    }
    cart->items[cart->count].productId = p->id;
    snprintf(cart->items[cart->count].productName, MAX_NAME, "%s", p->name);
    cart->items[cart->count].unitPrice = p->price;
    cart->items[cart->count].quantity = quantity;
    cart->items[cart->count].lineTotal = p->price * quantity;
    cart->count++;
    return 1;
}

static int getNextBillNumber(void) {
    FILE *fp = fopen(INVOICE_FILE, "r");
    char line[MAX_LINE];
    int maxId = 1000, id;
    if (fp) {
        while (fgets(line, sizeof line, fp))
            if (sscanf(line, "BILL|%d", &id) == 1 && id > maxId) maxId = id;
        fclose(fp);
    }
    return maxId + 1;
}

static int appendInvoice(int billNo, const Cart *cart, double subtotal, double tax, double total) {
    FILE *fp = fopen(INVOICE_FILE, "a");
    size_t i;
    time_t now = time(NULL);
    struct tm *tmInfo = localtime(&now);
    char dateTime[32] = "Unknown";
    if (!fp) { perror("Unable to open invoice file"); return 0; }
    if (tmInfo) strftime(dateTime, sizeof dateTime, "%Y-%m-%d %H:%M:%S", tmInfo);
    if (fprintf(fp, "BILL|%d|%s|%.2f|%.2f|%.2f\n", billNo, dateTime, subtotal, tax, total) < 0) {
        fclose(fp); return 0;
    }
    for (i = 0; i < cart->count; i++) {
        const BillItem *item = &cart->items[i];
        if (fprintf(fp, "ITEM|%d|%s|%d|%.2f|%.2f\n", item->productId,
                    item->productName, item->quantity, item->unitPrice, item->lineTotal) < 0) {
            fclose(fp); return 0;
        }
    }
    if (fputs("END\n", fp) == EOF) { fclose(fp); return 0; }
    return fclose(fp) == 0;
}

static void generateBill(void) {
    Cart cart;
    int id, quantity, index, choice;
    size_t i;
    double subtotal = 0.0, tax, total;
    int billNo;
    initCart(&cart);
    if (productCount == 0) { printf("No products available. Add inventory first.\n"); return; }
    printf("\n========== NEW CUSTOMER BILL ==========\n");
    for (;;) {
        id = readInt("Enter product ID (0 to finish): ", 0, 2147483647);
        if (id == 0) break;
        index = findProductIndex(id);
        if (index < 0) { printf("Product ID not found. Try again.\n"); continue; }
        printf("Selected: %s | Price: Rs. %.2f | Available: %d\n",
               products[index].name, products[index].price, products[index].quantity);
        quantity = readInt("Enter quantity: ", 1, 1000000000);
        {
            int alreadyInCart = 0;
            for (i = 0; i < cart.count; i++)
                if (cart.items[i].productId == id) alreadyInCart = cart.items[i].quantity;
            if (quantity + alreadyInCart > products[index].quantity) {
                printf("Insufficient stock. Available: %d; already in bill: %d.\n",
                       products[index].quantity, alreadyInCart);
                continue;
            }
        }
        if (!addCartItem(&cart, &products[index], quantity)) {
            printf("Unable to allocate memory for bill.\n"); freeCart(&cart); return;
        }
        printf("Item added to bill.\n");
        choice = readInt("Add another product? (1 = Yes, 0 = No): ", 0, 1);
        if (choice == 0) break;
    }
    if (cart.count == 0) { printf("No items selected. Bill cancelled.\n"); freeCart(&cart); return; }

    for (i = 0; i < cart.count; i++) subtotal += cart.items[i].lineTotal;
    tax = subtotal * TAX_RATE;
    total = subtotal + tax;

    printf("\n==================== CUSTOMER INVOICE ====================\n");
    billNo = getNextBillNumber();
    printf("Invoice No: INV-%d\n", billNo);
    {
        time_t now = time(NULL);
        struct tm *tmInfo = localtime(&now);
        char dateTime[32] = "Unknown";
        if (tmInfo) strftime(dateTime, sizeof dateTime, "%d-%m-%Y %H:%M", tmInfo);
        printf("Date      : %s\n", dateTime);
    }
    puts("----------------------------------------------------------");
    printf("%-6s %-22s %8s %8s %10s\n", "ID", "PRODUCT", "PRICE", "QTY", "AMOUNT");
    puts("----------------------------------------------------------");
    for (i = 0; i < cart.count; i++)
        printf("%-6d %-22.22s %8.2f %8d %10.2f\n", cart.items[i].productId,
               cart.items[i].productName, cart.items[i].unitPrice,
               cart.items[i].quantity, cart.items[i].lineTotal);
    puts("----------------------------------------------------------");
    printf("%-44s Rs. %10.2f\n", "Subtotal:", subtotal);
    printf("%-44s Rs. %10.2f\n", "Tax:", tax);
    printf("%-44s Rs. %10.2f\n", "GRAND TOTAL:", total);
    puts("==========================================================");

    /* Save invoice first. Only then deduct stock and persist updated inventory. */
    if (!appendInvoice(billNo, &cart, subtotal, tax, total)) {
        printf("Invoice could not be saved. Stock has not been changed.\n");
        freeCart(&cart); return;
    }
    for (i = 0; i < cart.count; i++) {
        index = findProductIndex(cart.items[i].productId);
        if (index >= 0) products[index].quantity -= cart.items[i].quantity;
    }
    if (!saveProducts()) {
        printf("WARNING: Invoice saved, but stock file update failed. Please reconcile stock.\n");
    } else {
        printf("\nBill saved to %s and stock updated successfully.\n", INVOICE_FILE);
    }
    freeCart(&cart);
}

static void showStockSummary(void) {
    size_t i;
    int totalUnits = 0, lowStock = 0;
    double inventoryValue = 0.0;
    for (i = 0; i < productCount; i++) {
        totalUnits += products[i].quantity;
        inventoryValue += products[i].price * products[i].quantity;
        if (products[i].quantity <= 5) lowStock++;
    }
    printf("\n=============== INVENTORY SUMMARY ===============\n");
    printf("Product types       : %zu\n", productCount);
    printf("Total units in stock: %d\n", totalUnits);
    printf("Low-stock products  : %d (5 units or fewer)\n", lowStock);
    printf("Stock value         : Rs. %.2f\n", inventoryValue);
    puts("==================================================");
}

static void showMenu(void) {
    puts("\n====================================================");
    puts("              INVENTORY + BILLING SYSTEM");
    puts("====================================================");
    puts("  1. Add New Product");
    puts("  2. View All Products");
    puts("  3. Search Product");
    puts("  4. Update Product");
    puts("  5. Delete Product");
    puts("  6. Generate Customer Bill");
    puts("  7. Inventory Summary");
    puts("  8. Save and Exit");
    puts("----------------------------------------------------");
}

int main(void) {
    int choice;
    loadProducts();
    printf("\nWelcome to Inventory + Billing System\n");
    printf("Loaded %zu product(s) from %s.\n", productCount, STOCK_FILE);
    for (;;) {
        showMenu();
        choice = readInt("Enter your choice (1-8): ", 1, 8);
        switch (choice) {
            case 1: addProduct(); break;
            case 2: listProducts(); break;
            case 3: searchProduct(); break;
            case 4: updateProduct(); break;
            case 5: deleteProduct(); break;
            case 6: generateBill(); break;
            case 7: showStockSummary(); break;
            case 8:
                if (saveProducts()) printf("Stock saved. Thank you for using the system!\n");
                else printf("Warning: stock could not be saved.\n");
                free(products);
                return EXIT_SUCCESS;
        }
    }
}
