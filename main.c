#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Data structure as specified in PRD
typedef struct {
    char country[64];
    int year;
    double co2;
    double gdp;
    double temp_anomaly;
    int extreme_events;
    int co2_missing;
    int gdp_missing;
    int temp_missing;
    int events_missing;
} Record;

// Function prototypes
int load_data(const char* path, Record** out_records, size_t* out_count);
void analyze_data(Record* records, size_t n);
void show_summary_stats(Record* records, size_t n);
void show_top_emitters(Record* records, size_t n);
void show_temperature_extremes(Record* records, size_t n);
void show_country_averages(Record* records, size_t n);
void show_yearly_trends(Record* records, size_t n);
int compare_co2_desc(const void* a, const void* b);
int compare_temp_desc(const void* a, const void* b);
int compare_temp_asc(const void* a, const void* b);
void print_header();
void print_record(const Record* r);
char* trim(char* str);

// Helper function to trim whitespace
char* trim(char* str) {
    char* end;
    while(isspace((unsigned char)*str)) str++;
    if(*str == 0) return str;
    end = str + strlen(str) - 1;
    while(end > str && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return str;
}

// Load CSV data into dynamic array
int load_data(const char* path, Record** out_records, size_t* out_count) {
    FILE* file = fopen(path, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s\n", path);
        return -1;
    }

    Record* records = NULL;
    size_t capacity = 1000;
    size_t count = 0;
    char line[512];

    records = malloc(capacity * sizeof(Record));
    if (!records) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fclose(file);
        return -1;
    }

    // Skip header line
    if (fgets(line, sizeof(line), file) == NULL) {
        fprintf(stderr, "Error: Empty file or read error\n");
        free(records);
        fclose(file);
        return -1;
    }

    while (fgets(line, sizeof(line), file)) {
        if (count >= capacity) {
            capacity *= 2;
            Record* temp = realloc(records, capacity * sizeof(Record));
            if (!temp) {
                fprintf(stderr, "Error: Memory reallocation failed\n");
                free(records);
                fclose(file);
                return -1;
            }
            records = temp;
        }

        Record r = {0};
        char* token;
        char* line_copy = strdup(line);

        // Parse country
        token = strtok(line_copy, ",");
        if (token) {
            strncpy(r.country, trim(token), sizeof(r.country) - 1);
        }

        // Parse year
        token = strtok(NULL, ",");
        if (token && strlen(trim(token)) > 0) {
            r.year = atoi(token);
        }

        // Parse CO2
        token = strtok(NULL, ",");
        if (token && strlen(trim(token)) > 0 && strcmp(trim(token), "") != 0) {
            r.co2 = atof(token);
            r.co2_missing = 0;
        } else {
            r.co2_missing = 1;
        }

        // Parse GDP
        token = strtok(NULL, ",");
        if (token && strlen(trim(token)) > 0 && strcmp(trim(token), "") != 0) {
            r.gdp = atof(token);
            r.gdp_missing = 0;
        } else {
            r.gdp_missing = 1;
        }

        // Parse temperature anomaly
        token = strtok(NULL, ",");
        if (token && strlen(trim(token)) > 0 && strcmp(trim(token), "") != 0) {
            r.temp_anomaly = atof(token);
            r.temp_missing = 0;
        } else {
            r.temp_missing = 1;
        }

        // Parse extreme events
        token = strtok(NULL, ",");
        if (token && strlen(trim(token)) > 0 && strcmp(trim(token), "") != 0) {
            r.extreme_events = atoi(token);
            r.events_missing = 0;
        } else {
            r.events_missing = 1;
        }

        records[count++] = r;
        free(line_copy);
    }

    fclose(file);
    *out_records = records;
    *out_count = count;
    return 0;
}

// Comparator functions
int compare_co2_desc(const void* a, const void* b) {
    const Record* ra = (const Record*)a;
    const Record* rb = (const Record*)b;
    if (ra->co2_missing && rb->co2_missing) return 0;
    if (ra->co2_missing) return 1;
    if (rb->co2_missing) return -1;
    if (ra->co2 > rb->co2) return -1;
    if (ra->co2 < rb->co2) return 1;
    return 0;
}

int compare_temp_desc(const void* a, const void* b) {
    const Record* ra = (const Record*)a;
    const Record* rb = (const Record*)b;
    if (ra->temp_missing && rb->temp_missing) return 0;
    if (ra->temp_missing) return 1;
    if (rb->temp_missing) return -1;
    if (ra->temp_anomaly > rb->temp_anomaly) return -1;
    if (ra->temp_anomaly < rb->temp_anomaly) return 1;
    return 0;
}

int compare_temp_asc(const void* a, const void* b) {
    return -compare_temp_desc(a, b);
}

// Print formatted header
void print_header() {
    printf("%-15s %-6s %-10s %-12s %-15s %-15s\n",
           "Country", "Year", "CO2", "GDP", "Temp_Anomaly", "Extreme_Events");
    printf("-------------------------------------------------------------------------------\n");
}

// Print formatted record
void print_record(const Record* r) {
    printf("%-15s %-6d ", r->country, r->year);

    if (r->co2_missing) printf("%-10s ", "N/A");
    else printf("%-10.2f ", r->co2);

    if (r->gdp_missing) printf("%-12s ", "N/A");
    else printf("%-12.2f ", r->gdp);

    if (r->temp_missing) printf("%-15s ", "N/A");
    else printf("%-15.2f ", r->temp_anomaly);

    if (r->events_missing) printf("%-15s\n", "N/A");
    else printf("%-15d\n", r->extreme_events);
}

// Show summary statistics
void show_summary_stats(Record* records, size_t n) {
    printf("=== CLIMATE DATA SUMMARY ===\n");
    printf("Total records: %zu\n\n", n);

    // Count unique countries and years
    char countries[200][64];
    int years[200];
    int country_count = 0, year_count = 0;

    for (size_t i = 0; i < n; i++) {
        // Check countries
        int found = 0;
        for (int j = 0; j < country_count; j++) {
            if (strcmp(countries[j], records[i].country) == 0) {
                found = 1;
                break;
            }
        }
        if (!found && country_count < 200) {
            strcpy(countries[country_count++], records[i].country);
        }

        // Check years
        found = 0;
        for (int j = 0; j < year_count; j++) {
            if (years[j] == records[i].year) {
                found = 1;
                break;
            }
        }
        if (!found && year_count < 200) {
            years[year_count++] = records[i].year;
        }
    }

    printf("Countries covered: %d\n", country_count);
    printf("Year range: ");
    if (year_count > 0) {
        int min_year = years[0], max_year = years[0];
        for (int i = 1; i < year_count; i++) {
            if (years[i] < min_year) min_year = years[i];
            if (years[i] > max_year) max_year = years[i];
        }
        printf("%d - %d\n", min_year, max_year);
    }

    // Data completeness
    size_t co2_complete = 0, gdp_complete = 0, temp_complete = 0, events_complete = 0;
    for (size_t i = 0; i < n; i++) {
        if (!records[i].co2_missing) co2_complete++;
        if (!records[i].gdp_missing) gdp_complete++;
        if (!records[i].temp_missing) temp_complete++;
        if (!records[i].events_missing) events_complete++;
    }

    printf("\nData Completeness:\n");
    printf("CO2 data: %zu/%zu (%.1f%%)\n", co2_complete, n, (double)co2_complete/n*100);
    printf("GDP data: %zu/%zu (%.1f%%)\n", gdp_complete, n, (double)gdp_complete/n*100);
    printf("Temperature data: %zu/%zu (%.1f%%)\n", temp_complete, n, (double)temp_complete/n*100);
    printf("Extreme events data: %zu/%zu (%.1f%%)\n", events_complete, n, (double)events_complete/n*100);
    printf("\n");
}

// Show top CO2 emitters
void show_top_emitters(Record* records, size_t n) {
    printf("=== TOP 10 CO2 EMITTERS (ALL YEARS) ===\n");

    // Create a copy for sorting
    Record* sorted = malloc(n * sizeof(Record));
    size_t valid_count = 0;

    for (size_t i = 0; i < n; i++) {
        if (!records[i].co2_missing) {
            sorted[valid_count++] = records[i];
        }
    }

    qsort(sorted, valid_count, sizeof(Record), compare_co2_desc);

    print_header();
    for (size_t i = 0; i < 10 && i < valid_count; i++) {
        print_record(&sorted[i]);
    }
    printf("\n");

    free(sorted);
}

// Show temperature extremes
void show_temperature_extremes(Record* records, size_t n) {
    printf("=== TEMPERATURE EXTREMES ===\n");

    Record* temp_records = malloc(n * sizeof(Record));
    size_t temp_count = 0;

    for (size_t i = 0; i < n; i++) {
        if (!records[i].temp_missing) {
            temp_records[temp_count++] = records[i];
        }
    }

    if (temp_count == 0) {
        printf("No temperature data available.\n\n");
        free(temp_records);
        return;
    }

    // Sort by temperature descending for hottest
    qsort(temp_records, temp_count, sizeof(Record), compare_temp_desc);

    printf("Hottest 5 records:\n");
    print_header();
    for (size_t i = 0; i < 5 && i < temp_count; i++) {
        print_record(&temp_records[i]);
    }

    printf("\nCoolest 5 records:\n");
    print_header();
    for (size_t i = temp_count > 5 ? temp_count - 5 : 0; i < temp_count; i++) {
        print_record(&temp_records[i]);
    }
    printf("\n");

    free(temp_records);
}

// Show country averages for major countries
void show_country_averages(Record* records, size_t n) {
    printf("=== COUNTRY AVERAGES (Countries with 10+ records) ===\n");

    // Find countries with sufficient data
    char countries[100][64];
    int country_counts[100];
    int unique_countries = 0;

    for (size_t i = 0; i < n; i++) {
        int found = -1;
        for (int j = 0; j < unique_countries; j++) {
            if (strcmp(countries[j], records[i].country) == 0) {
                found = j;
                break;
            }
        }
        if (found >= 0) {
            country_counts[found]++;
        } else if (unique_countries < 100) {
            strcpy(countries[unique_countries], records[i].country);
            country_counts[unique_countries] = 1;
            unique_countries++;
        }
    }

    printf("%-15s %-10s %-12s %-15s %-15s %-8s\n",
           "Country", "Avg_CO2", "Avg_GDP", "Avg_Temp", "Avg_Events", "Records");
    printf("--------------------------------------------------------------------------------\n");

    for (int c = 0; c < unique_countries; c++) {
        if (country_counts[c] >= 10) {
            double co2_sum = 0, gdp_sum = 0, temp_sum = 0;
            int events_sum = 0;
            int co2_count = 0, gdp_count = 0, temp_count = 0, events_count = 0;

            for (size_t i = 0; i < n; i++) {
                if (strcmp(records[i].country, countries[c]) == 0) {
                    if (!records[i].co2_missing) {
                        co2_sum += records[i].co2;
                        co2_count++;
                    }
                    if (!records[i].gdp_missing) {
                        gdp_sum += records[i].gdp;
                        gdp_count++;
                    }
                    if (!records[i].temp_missing) {
                        temp_sum += records[i].temp_anomaly;
                        temp_count++;
                    }
                    if (!records[i].events_missing) {
                        events_sum += records[i].extreme_events;
                        events_count++;
                    }
                }
            }

            printf("%-15s %-10.2f %-12.2f %-15.2f %-15.1f %-8d\n",
                   countries[c],
                   co2_count ? co2_sum/co2_count : 0,
                   gdp_count ? gdp_sum/gdp_count : 0,
                   temp_count ? temp_sum/temp_count : 0,
                   events_count ? (double)events_sum/events_count : 0,
                   country_counts[c]);
        }
    }
    printf("\n");
}

// Show yearly trends
void show_yearly_trends(Record* records, size_t n) {
    printf("=== RECENT YEARLY TRENDS (Last 10 years available) ===\n");

    // Find unique years
    int years[200];
    int year_count = 0;

    for (size_t i = 0; i < n; i++) {
        int found = 0;
        for (int j = 0; j < year_count; j++) {
            if (years[j] == records[i].year) {
                found = 1;
                break;
            }
        }
        if (!found && year_count < 200) {
            years[year_count++] = records[i].year;
        }
    }

    // Sort years
    for (int i = 0; i < year_count - 1; i++) {
        for (int j = 0; j < year_count - i - 1; j++) {
            if (years[j] > years[j + 1]) {
                int temp = years[j];
                years[j] = years[j + 1];
                years[j + 1] = temp;
            }
        }
    }

    printf("%-6s %-10s %-12s %-15s %-15s\n", "Year", "Avg_CO2", "Avg_GDP", "Avg_Temp", "Avg_Events");
    printf("---------------------------------------------------------------\n");

    int start_year = year_count > 10 ? year_count - 10 : 0;
    for (int y = start_year; y < year_count; y++) {
        double co2_sum = 0, gdp_sum = 0, temp_sum = 0;
        int events_sum = 0;
        int co2_count = 0, gdp_count = 0, temp_count = 0, events_count = 0;

        for (size_t i = 0; i < n; i++) {
            if (records[i].year == years[y]) {
                if (!records[i].co2_missing) {
                    co2_sum += records[i].co2;
                    co2_count++;
                }
                if (!records[i].gdp_missing) {
                    gdp_sum += records[i].gdp;
                    gdp_count++;
                }
                if (!records[i].temp_missing) {
                    temp_sum += records[i].temp_anomaly;
                    temp_count++;
                }
                if (!records[i].events_missing) {
                    events_sum += records[i].extreme_events;
                    events_count++;
                }
            }
        }

        printf("%-6d %-10.2f %-12.2f %-15.2f %-15.1f\n",
               years[y],
               co2_count ? co2_sum/co2_count : 0,
               gdp_count ? gdp_sum/gdp_count : 0,
               temp_count ? temp_sum/temp_count : 0,
               events_count ? (double)events_sum/events_count : 0);
    }
    printf("\n");
}

// Main analysis function
void analyze_data(Record* records, size_t n) {
    show_summary_stats(records, n);
    show_top_emitters(records, n);
    show_temperature_extremes(records, n);
    show_country_averages(records, n);
    show_yearly_trends(records, n);
}

int main(int argc, char** argv) {
    const char* csv_file = "C:\\Users\\ASUS\\Downloads\\global_warming_dataset.csv";

    Record* records;
    size_t record_count;

    // Load and analyze data
    if (load_data(csv_file, &records, &record_count) == 0) {
        analyze_data(records, record_count);
        free(records);
    }

    return 0;
}
