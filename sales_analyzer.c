/*
 * Daily Sales Analyzer
 * Reads today's and yesterday's sales files and shows:
 *   total revenue, best selling product, average bill,
 *   lowest selling product, and the change from yesterday.
 *
 * File format (one item per line):  BillNo ProductName Quantity UnitPrice
 * Example:                          101 Pen 3 10.50
 */
#include <stdio.h>
#include <string.h>

#define MAX_PRODUCTS 50
#define MAX_BILLS    500
#define NAME_LEN     30

struct Product {
    char   name[NAME_LEN];
    int    quantity;
    double revenue;
};

struct Summary {
    struct Product products[MAX_PRODUCTS];
    int    productCount;
    int    billIds[MAX_BILLS];
    int    billCount;
    double totalRevenue;
    double averageBill;
    int    bestIndex;
    int    lowestIndex;
};

/* Find a product by name, add it if it is new. Returns its index. */
int findOrAddProduct(struct Summary *s, const char *name)
{
    int i;
    for (i = 0; i < s->productCount; i++) {
        if (strcmp(s->products[i].name, name) == 0)
            return i;
    }
    if (s->productCount >= MAX_PRODUCTS)
        return -1;
    strcpy(s->products[s->productCount].name, name);
    s->products[s->productCount].quantity = 0;
    s->products[s->productCount].revenue  = 0.0;
    return s->productCount++;
}

/* Count each bill number only once. */
void recordBill(struct Summary *s, int billNo)
{
    int i;
    for (i = 0; i < s->billCount; i++) {
        if (s->billIds[i] == billNo)
            return;
    }
    if (s->billCount < MAX_BILLS)
        s->billIds[s->billCount++] = billNo;
}

/* Read a sales file and fill the summary. Returns 1 on success, 0 on error. */
int loadSales(const char *filename, struct Summary *s)
{
    FILE *fp = fopen(filename, "r");
    char  name[NAME_LEN];
    int   billNo, qty, idx, i;
    double price;

    memset(s, 0, sizeof(*s));
    if (fp == NULL) {
        printf("Error: cannot open file '%s'\n", filename);
        return 0;
    }

    while (fscanf(fp, "%d %29s %d %lf", &billNo, name, &qty, &price) == 4) {
        idx = findOrAddProduct(s, name);
        if (idx < 0)
            continue;
        s->products[idx].quantity += qty;
        s->products[idx].revenue  += qty * price;
        s->totalRevenue           += qty * price;
        recordBill(s, billNo);
    }
    fclose(fp);

    if (s->productCount == 0) {
        printf("Error: no valid sales data in '%s'\n", filename);
        return 0;
    }

    s->averageBill = s->totalRevenue / s->billCount;
    s->bestIndex = s->lowestIndex = 0;
    for (i = 1; i < s->productCount; i++) {
        if (s->products[i].quantity > s->products[s->bestIndex].quantity)
            s->bestIndex = i;
        if (s->products[i].quantity < s->products[s->lowestIndex].quantity)
            s->lowestIndex = i;
    }
    return 1;
}

void showSummary(const char *title, const struct Summary *s)
{
    printf("\n===== %s =====\n", title);
    printf("Total Revenue       : Rs %.2f\n", s->totalRevenue);
    printf("Number of Bills     : %d\n", s->billCount);
    printf("Average Bill        : Rs %.2f\n", s->averageBill);
    printf("Best Selling Product: %s (%d units)\n",
           s->products[s->bestIndex].name, s->products[s->bestIndex].quantity);
    printf("Lowest Sale Product : %s (%d units)\n",
           s->products[s->lowestIndex].name, s->products[s->lowestIndex].quantity);
}

double percentChange(double today, double yesterday)
{
    if (yesterday == 0.0)
        return 0.0;
    return (today - yesterday) / yesterday * 100.0;
}

void compareSales(const struct Summary *t, const struct Summary *y)
{
    int i, j;
    double diff;

    printf("\n===== TODAY vs YESTERDAY =====\n");
    diff = t->totalRevenue - y->totalRevenue;
    printf("Revenue change      : %+.2f (%+.1f%%)\n", diff,
           percentChange(t->totalRevenue, y->totalRevenue));
    diff = t->averageBill - y->averageBill;
    printf("Average bill change : %+.2f (%+.1f%%)\n", diff,
           percentChange(t->averageBill, y->averageBill));

    printf("\n%-12s %8s %10s %8s\n", "Product", "Today", "Yesterday", "Change");
    for (i = 0; i < t->productCount; i++) {
        int yq = 0;
        for (j = 0; j < y->productCount; j++) {
            if (strcmp(t->products[i].name, y->products[j].name) == 0)
                yq = y->products[j].quantity;
        }
        printf("%-12s %8d %10d %+8d\n", t->products[i].name,
               t->products[i].quantity, yq, t->products[i].quantity - yq);
    }
}

int main(int argc, char *argv[])
{
    const char *todayFile     = (argc > 1) ? argv[1] : "sales_today.txt";
    const char *yesterdayFile = (argc > 2) ? argv[2] : "sales_yesterday.txt";
    struct Summary today, yesterday;

    printf("DAILY SALES ANALYZER\n");

    if (!loadSales(todayFile, &today))
        return 1;
    showSummary("TODAY'S SALES", &today);

    if (loadSales(yesterdayFile, &yesterday)) {
        showSummary("YESTERDAY'S SALES", &yesterday);
        compareSales(&today, &yesterday);
    } else {
        printf("Skipping comparison (yesterday's file not available).\n");
    }
    return 0;
}