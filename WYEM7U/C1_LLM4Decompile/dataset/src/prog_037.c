/* prog_037 - Warehouse inventory with FIFO costing (WYEM7U)
 * Products hold stock as FIFO batches with unit costs. Receipts add
 * batches, shipments consume the oldest stock first and book cost of
 * goods sold. Includes reorder-point logic, economic order quantity,
 * ABC classification by value and a stock valuation report. */
#include <stdio.h>
#include <string.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXP 8
#define MAXB 16

typedef struct {
    int qty;
    double unit_cost;
} Batch;

typedef struct {
    char sku[12];
    char name[24];
    Batch batches[MAXB];
    int nbatches;
    int reorder_point;
    int annual_demand;
    double order_cost;
    double holding_rate;
    double price;
    int shipped;
    double revenue;
    double cogs;
    int stockouts;
} Product;

static Product products[MAXP];
static int nproducts;

static int add_product(const char *sku, const char *name, double price, int rop, int demand) {
    Product *p = &products[nproducts];
    memset(p, 0, sizeof(*p));
    strncpy(p->sku, sku, sizeof(p->sku) - 1);
    strncpy(p->name, name, sizeof(p->name) - 1);
    p->price = price;
    p->reorder_point = rop;
    p->annual_demand = demand;
    p->order_cost = 45.0;
    p->holding_rate = 0.22;
    return nproducts++;
}

static int on_hand(const Product *p) {
    int q = 0;
    for (int i = 0; i < p->nbatches; i++) q += p->batches[i].qty;
    return q;
}

static double stock_value(const Product *p) {
    double v = 0.0;
    for (int i = 0; i < p->nbatches; i++) v += p->batches[i].qty * p->batches[i].unit_cost;
    return v;
}

static void receive(int id, int qty, double unit_cost) {
    Product *p = &products[id];
    if (p->nbatches < MAXB) {
        p->batches[p->nbatches].qty = qty;
        p->batches[p->nbatches].unit_cost = unit_cost;
        p->nbatches++;
    }
}

static void drop_empty_batches(Product *p) {
    int k = 0;
    for (int i = 0; i < p->nbatches; i++) {
        if (p->batches[i].qty > 0) p->batches[k++] = p->batches[i];
    }
    p->nbatches = k;
}

/* ships as much as possible, oldest batches first; returns quantity shipped */
static int ship(int id, int qty) {
    Product *p = &products[id];
    int need = qty;
    double cost = 0.0;
    for (int i = 0; i < p->nbatches && need > 0; i++) {
        int take = p->batches[i].qty < need ? p->batches[i].qty : need;
        p->batches[i].qty -= take;
        cost += take * p->batches[i].unit_cost;
        need -= take;
    }
    int sent = qty - need;
    if (need > 0) p->stockouts++;
    p->shipped += sent;
    p->revenue += sent * p->price;
    p->cogs += cost;
    drop_empty_batches(p);
    return sent;
}

static double avg_unit_cost(const Product *p) {
    int q = on_hand(p);
    return q ? stock_value(p) / q : 0.0;
}

static int eoq(const Product *p) {
    double unit = avg_unit_cost(p);
    if (unit <= 0.0) unit = p->price * 0.6;
    double h = unit * p->holding_rate;
    return (int)(sqrt(2.0 * p->annual_demand * p->order_cost / h) + 0.5);
}

static void reorder_check(int day) {
    for (int i = 0; i < nproducts; i++) {
        Product *p = &products[i];
        if (on_hand(p) <= p->reorder_point) {
            int q = eoq(p);
            double cost = avg_unit_cost(p) > 0 ? avg_unit_cost(p) * 1.03 : p->price * 0.6;
            printf("  day %2d: reorder %-8s on hand %3d <= rop %3d, ordering EOQ %d\n", day, p->sku, on_hand(p),
                   p->reorder_point, q);
            receive(i, q, cost);
        }
    }
}

static void valuation_report(void) {
    double total = 0.0;
    printf("  %-8s %-14s %6s %10s %9s\n", "sku", "name", "qty", "value", "avg cost");
    for (int i = 0; i < nproducts; i++) {
        Product *p = &products[i];
        double v = stock_value(p);
        total += v;
        printf("  %-8s %-14s %6d %10.2f %9.3f\n", p->sku, p->name, on_hand(p), v, avg_unit_cost(p));
    }
    printf("  total inventory value: %.2f\n", total);
}

static void profit_report(void) {
    double rev = 0.0;
    double cogs = 0.0;
    for (int i = 0; i < nproducts; i++) {
        Product *p = &products[i];
        double margin = p->revenue > 0 ? 100.0 * (p->revenue - p->cogs) / p->revenue : 0.0;
        printf("  %-8s shipped %4d revenue %9.2f cogs %9.2f margin %5.1f%% stockouts %d\n", p->sku, p->shipped,
               p->revenue, p->cogs, margin, p->stockouts);
        rev += p->revenue;
        cogs += p->cogs;
    }
    printf("  gross profit %.2f on revenue %.2f\n", rev - cogs, rev);
}

static int cmp_value_desc(int a, int b) {
    double va = products[a].annual_demand * products[a].price;
    double vb = products[b].annual_demand * products[b].price;
    return va < vb;
}

static void abc_classification(void) {
    int order[MAXP];
    double total = 0.0;
    for (int i = 0; i < nproducts; i++) {
        order[i] = i;
        total += products[i].annual_demand * products[i].price;
    }
    for (int i = 1; i < nproducts; i++) {
        int k = order[i];
        int j = i - 1;
        while (j >= 0 && cmp_value_desc(order[j], k)) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = k;
    }
    double cumulative = 0.0;
    for (int r = 0; r < nproducts; r++) {
        Product *p = &products[order[r]];
        double v = p->annual_demand * p->price;
        cumulative += v;
        double share = 100.0 * cumulative / total;
        char cls = share <= 70.0 ? 'A' : (share <= 90.0 ? 'B' : 'C');
        printf("  %-8s annual value %10.2f cumulative %5.1f%% class %c\n", p->sku, v, share, cls);
    }
}

static int demand_for(int product, int day) {
    unsigned int h = (unsigned int)(product * 7919 + day * 104729);
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    int base[MAXP] = {12, 3, 25, 6, 1, 9, 0, 0};
    return base[product] + (int)(h % 7u) - 3;
}

/* safety stock = z * sigma(daily demand) * sqrt(lead time days) */
static double safety_stock(int product, int days, int lead_time, double z) {
    double sum = 0.0;
    double sumsq = 0.0;
    for (int day = 1; day <= days; day++) {
        int d = demand_for(product, day);
        if (d < 0) d = 0;
        sum += d;
        sumsq += (double)d * d;
    }
    double mean = sum / days;
    double var = sumsq / days - mean * mean;
    if (var < 0) var = 0;
    return z * sqrt(var) * sqrt((double)lead_time);
}

static double turnover(const Product *p) {
    double avg_stock = stock_value(p);
    return avg_stock > 0 ? p->cogs / avg_stock : 0.0;
}

int main(void) {
    printf("Warehouse inventory [%s]\n", NEPTUN);
    int cable = add_product("CBL-01", "patch cable", 4.90, 60, 3600);
    int router = add_product("RTR-77", "edge router", 289.00, 8, 700);
    int bolt = add_product("BLT-M6", "m6 bolt", 0.35, 150, 9000);
    int disk = add_product("SSD-1T", "ssd 1tb", 79.00, 20, 1500);
    int rack = add_product("RCK-42", "42u rack", 1150.00, 2, 120);
    int fan = add_product("FAN-12", "120mm fan", 11.50, 40, 2400);

    receive(cable, 200, 2.10);
    receive(cable, 100, 2.30);
    receive(router, 20, 201.00);
    receive(bolt, 1000, 0.08);
    receive(disk, 50, 52.00);
    receive(disk, 30, 55.50);
    receive(rack, 5, 790.00);
    receive(fan, 80, 6.10);

    printf("opening valuation:\n");
    valuation_report();
    printf("30-day simulation:\n");
    for (int day = 1; day <= 30; day++) {
        for (int p = 0; p < nproducts; p++) {
            int d = demand_for(p, day);
            if (d > 0) ship(p, d);
        }
        if (day % 5 == 0) reorder_check(day);
    }
    printf("closing valuation:\n");
    valuation_report();
    printf("profit by product:\n");
    profit_report();
    printf("ABC classification:\n");
    abc_classification();
    for (int p = 0; p < nproducts; p++)
        printf("  %-8s EOQ %4d  safety stock (z=1.65, lead 4d) %6.1f  turnover %.2f\n", products[p].sku,
               eoq(&products[p]), safety_stock(p, 30, 4, 1.65), turnover(&products[p]));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
