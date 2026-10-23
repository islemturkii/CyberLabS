/* prog_034 - Calendar computations (WYEM7U)
 * Gregorian leap years, day-of-week by Zeller and by Sakamoto, Julian Day
 * Numbers, date differences and additions, ISO week numbers, Easter
 * dates (anonymous Gregorian algorithm), month calendars and the count
 * of Friday-the-13ths per year. */
#include <stdio.h>

static const char NEPTUN[] = "WYEM7U";

static const char *WEEKDAY[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char *MONTH[12] = {"January", "February", "March", "April", "May", "June", "July",
                                "August", "September", "October", "November", "December"};

typedef struct {
    int year;
    int month;
    int day;
} Date;

static int is_leap(int y) {
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

static int days_in_month(int y, int m) {
    static const int dm[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && is_leap(y)) return 29;
    return dm[m - 1];
}

static int valid_date(Date d) {
    if (d.month < 1 || d.month > 12) return 0;
    if (d.day < 1 || d.day > days_in_month(d.year, d.month)) return 0;
    return 1;
}

/* Zeller's congruence: 0 = Saturday ... 6 = Friday, converted to 0 = Sunday */
static int weekday_zeller(Date d) {
    int m = d.month;
    int y = d.year;
    if (m < 3) {
        m += 12;
        y--;
    }
    int k = y % 100;
    int j = y / 100;
    int h = (d.day + 13 * (m + 1) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
    return (h + 6) % 7;
}

static int weekday_sakamoto(Date d) {
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = d.year;
    if (d.month < 3) y--;
    return (y + y / 4 - y / 100 + y / 400 + t[d.month - 1] + d.day) % 7;
}

static long julian_day(Date d) {
    int a = (14 - d.month) / 12;
    long y = d.year + 4800 - a;
    long m = d.month + 12 * a - 3;
    return d.day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
}

static Date from_julian(long jdn) {
    long a = jdn + 32044;
    long b = (4 * a + 3) / 146097;
    long c = a - 146097 * b / 4;
    long d = (4 * c + 3) / 1461;
    long e = c - 1461 * d / 4;
    long m = (5 * e + 2) / 153;
    Date r;
    r.day = (int)(e - (153 * m + 2) / 5 + 1);
    r.month = (int)(m + 3 - 12 * (m / 10));
    r.year = (int)(100 * b + d - 4800 + m / 10);
    return r;
}

static long days_between(Date a, Date b) {
    return julian_day(b) - julian_day(a);
}

static Date add_days(Date d, long n) {
    return from_julian(julian_day(d) + n);
}

static int day_of_year(Date d) {
    int n = d.day;
    for (int m = 1; m < d.month; m++) n += days_in_month(d.year, m);
    return n;
}

static int iso_week(Date d, int *iso_year) {
    int wd = (weekday_sakamoto(d) + 6) % 7;
    Date thursday = add_days(d, 3 - wd);
    *iso_year = thursday.year;
    Date jan1 = {thursday.year, 1, 1};
    return (int)(days_between(jan1, thursday) / 7) + 1;
}

static Date easter(int y) {
    int a = y % 19;
    int b = y / 100;
    int c = y % 100;
    int d = b / 4;
    int e = b % 4;
    int f = (b + 8) / 25;
    int g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30;
    int i = c / 4;
    int k = c % 4;
    int l = (32 + 2 * e + 2 * i - h - k) % 7;
    int m = (a + 11 * h + 22 * l) / 451;
    Date r;
    r.year = y;
    r.month = (h + l - 7 * m + 114) / 31;
    r.day = (h + l - 7 * m + 114) % 31 + 1;
    return r;
}

static void print_date(const char *label, Date d) {
    printf("%s%04d-%02d-%02d (%s)\n", label, d.year, d.month, d.day, WEEKDAY[weekday_sakamoto(d)]);
}

static void print_month(int y, int m) {
    printf("    %s %d\n  Mo Tu We Th Fr Sa Su\n  ", MONTH[m - 1], y);
    Date first = {y, m, 1};
    int offset = (weekday_sakamoto(first) + 6) % 7;
    for (int i = 0; i < offset; i++) printf("   ");
    for (int day = 1; day <= days_in_month(y, m); day++) {
        printf("%2d ", day);
        if ((offset + day) % 7 == 0) printf("\n  ");
    }
    printf("\n");
}

static int friday13_count(int y) {
    int c = 0;
    for (int m = 1; m <= 12; m++) {
        Date d = {y, m, 13};
        if (weekday_sakamoto(d) == 5) c++;
    }
    return c;
}

static int weekdays_between(Date a, Date b) {
    int count = 0;
    long start = julian_day(a);
    long end = julian_day(b);
    for (long j = start; j < end; j++) {
        Date d = from_julian(j);
        int wd = weekday_sakamoto(d);
        if (wd != 0 && wd != 6) count++;
    }
    return count;
}

static int leap_years_in(int from, int to) {
    int c = 0;
    for (int y = from; y <= to; y++) c += is_leap(y);
    return c;
}

/* n-th given weekday of a month, e.g. 4th Thursday of November */
static Date nth_weekday(int y, int m, int weekday, int n) {
    Date first = {y, m, 1};
    int offset = (weekday - weekday_sakamoto(first) + 7) % 7;
    Date r = {y, m, 1 + offset + 7 * (n - 1)};
    return r;
}

static Date last_weekday(int y, int m, int weekday) {
    Date last = {y, m, days_in_month(y, m)};
    int back = (weekday_sakamoto(last) - weekday + 7) % 7;
    last.day -= back;
    return last;
}

static void age_between(Date birth, Date now, int *years, int *months, int *days) {
    *years = now.year - birth.year;
    *months = now.month - birth.month;
    *days = now.day - birth.day;
    if (*days < 0) {
        (*months)--;
        int pm = now.month == 1 ? 12 : now.month - 1;
        int py = now.month == 1 ? now.year - 1 : now.year;
        *days += days_in_month(py, pm);
    }
    if (*months < 0) {
        (*years)--;
        *months += 12;
    }
}

/* approximate moon age in days using a mean synodic month from a known new moon */
static double moon_age(Date d) {
    double synodic = 29.530588853;
    double since = (double)(julian_day(d) - julian_day((Date){2000, 1, 6}));
    double age = since - synodic * (long)(since / synodic);
    return age < 0 ? age + synodic : age;
}

int main(void) {
    printf("Calendar computations [%s]\n", NEPTUN);
    Date today = {2026, 10, 22};
    Date deadline = {2026, 11, 10};
    Date epoch = {1970, 1, 1};
    print_date("today:    ", today);
    print_date("deadline: ", deadline);
    printf("days until deadline: %ld, weekdays: %d\n", days_between(today, deadline), weekdays_between(today, deadline));
    printf("days since unix epoch: %ld\n", days_between(epoch, today));
    printf("julian day number of today: %ld\n", julian_day(today));
    printf("day of year: %d\n", day_of_year(today));

    int agree = 1;
    for (long j = julian_day((Date){1900, 1, 1}); j < julian_day((Date){2100, 1, 1}); j += 37) {
        Date d = from_julian(j);
        if (weekday_zeller(d) != weekday_sakamoto(d)) agree = 0;
        if (julian_day(d) != j) agree = 0;
    }
    printf("zeller/sakamoto/jdn round trips agree 1900-2100: %s\n", agree ? "yes" : "no");

    Date checks[] = {{2024, 2, 29}, {2023, 2, 29}, {2000, 2, 29}, {1900, 2, 29}, {2026, 4, 31}};
    for (int i = 0; i < 5; i++)
        printf("valid %04d-%02d-%02d: %d\n", checks[i].year, checks[i].month, checks[i].day, valid_date(checks[i]));

    print_date("today + 100 days:  ", add_days(today, 100));
    print_date("today - 1000 days: ", add_days(today, -1000));

    int years[] = {2020, 2026, 2027, 2028};
    for (int i = 0; i < 4; i++) {
        int iy;
        Date jan1 = {years[i], 1, 1};
        int w = iso_week(jan1, &iy);
        printf("%d-01-01 is ISO week %d of %d; Easter ", years[i], w, iy);
        Date e = easter(years[i]);
        printf("%04d-%02d-%02d; Friday 13ths: %d\n", e.year, e.month, e.day, friday13_count(years[i]));
    }
    int iy = 0;
    int week_today = iso_week(today, &iy);
    printf("today is ISO week %d of %d\n", week_today, iy);
    printf("leap years 1900-2100: %d\n", leap_years_in(1900, 2100));
    print_date("4th Thursday Nov 2026: ", nth_weekday(2026, 11, 4, 4));
    print_date("last Monday May 2027:  ", last_weekday(2027, 5, 1));
    print_date("2nd Sunday May 2026:   ", nth_weekday(2026, 5, 0, 2));
    int ay, am, ad;
    age_between((Date){2000, 2, 29}, today, &ay, &am, &ad);
    printf("age of someone born 2000-02-29: %d years %d months %d days\n", ay, am, ad);
    printf("approximate moon age today: %.1f days\n", moon_age(today));
    print_month(2026, 11);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
