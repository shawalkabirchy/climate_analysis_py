import os
import time
from typing import List, Dict, Any


class ClimateDataAnalyzer:
    
    def __init__(self):
        self.data: List[Dict[str, Any]] = []
        self.load_time: float = 0.0
        self.record_count: int = 0
    
    def load_data(self, filepath: str) -> bool:
        start_time = time.time()
        
        try:
            with open(filepath, 'r', encoding='utf-8') as file:
                header_line = file.readline().strip()
                if not header_line:
                    print("Error: Empty file or no header found")
                    return False
                
                headers = [h.strip() for h in header_line.split(',')]
                
                self.data = []
                line_count = 0
                
                for line_num, line in enumerate(file, start=2):
                    line = line.strip()
                    if not line:
                        continue
                    
                    values = [v.strip() for v in line.split(',')]
                    
                    if len(values) != len(headers):
                        print(f"Warning: Line {line_num} has {len(values)} values, expected {len(headers)}")
                        continue
                    
                    record = {}
                    for i, header in enumerate(headers):
                        try:
                            value = values[i]
                            
                            if header in ['Year', 'Extreme_Weather_Events']:
                                record[header] = int(float(value)) if value else 0
                            elif header == 'Country':
                                record[header] = str(value)
                            else:
                                record[header] = float(value) if value else 0.0
                                
                        except (ValueError, IndexError) as e:
                            print(f"Warning: Error parsing {header} value '{values[i] if i < len(values) else 'missing'}' at line {line_num}")
                            if header in ['Year', 'Extreme_Weather_Events']:
                                record[header] = 0
                            elif header == 'Country':
                                record[header] = f"Unknown_{line_num}"
                            else:
                                record[header] = 0.0
                    
                    self.data.append(record)
                    line_count += 1
                
                self.record_count = len(self.data)
                self.load_time = time.time() - start_time
                
                print(f"Successfully loaded {self.record_count} records in {self.load_time:.2f} seconds")
                
                return True
                
        except FileNotFoundError:
            print(f"Error: File '{filepath}' not found")
            return False
        except Exception as e:
            print(f"Error loading data: {str(e)}")
            return False
    
    def search_by_country(self, country: str) -> List[Dict[str, Any]]:
        if not self.data:
            print("No data loaded. Please load data first.")
            return []
        
        start_time = time.time()
        results = []
        
        country_lower = country.lower()
        
        for record in self.data:
            if record.get('Country', '').lower() == country_lower:
                results.append(record)
        
        search_time = time.time() - start_time
        print(f"Found {len(results)} records for '{country}' in {search_time:.4f} seconds")
        
        return results
    
    def search_by_year_range(self, start_year: int, end_year: int) -> List[Dict[str, Any]]:
        if not self.data:
            print("No data loaded. Please load data first.")
            return []
        
        start_time = time.time()
        results = []
        
        for record in self.data:
            year = record.get('Year', 0)
            if start_year <= year <= end_year:
                results.append(record)
        
        search_time = time.time() - start_time
        print(f"Found {len(results)} records for years {start_year}-{end_year} in {search_time:.4f} seconds")
        
        return results
    
    def find_extreme_events(self) -> Dict[str, Any]:
        if not self.data:
            print("No data loaded. Please load data first.")
            return {}
        
        start_time = time.time()
        country_events = {}
        
        for record in self.data:
            country = record.get('Country', 'Unknown')
            events = record.get('Extreme_Weather_Events', 0)
            
            if country not in country_events:
                country_events[country] = {'total': 0, 'count': 0, 'years': []}
            
            country_events[country]['total'] += events
            country_events[country]['count'] += 1
            country_events[country]['years'].append(record.get('Year', 0))
        
        country_averages = {}
        for country, data in country_events.items():
            if data['count'] > 0:
                country_averages[country] = {
                    'average': data['total'] / data['count'],
                    'total': data['total'],
                    'years_covered': data['count'],
                    'year_range': f"{min(data['years'])}-{max(data['years'])}"
                }
        
        if not country_averages:
            return {}
        
        max_country = max(country_averages.items(), key=lambda x: x[1]['average'])
        min_country = min(country_averages.items(), key=lambda x: x[1]['average'])
        
        search_time = time.time() - start_time
        
        result = {
            'highest': {
                'country': max_country[0],
                'average_events': max_country[1]['average'],
                'total_events': max_country[1]['total'],
                'years_covered': max_country[1]['years_covered'],
                'year_range': max_country[1]['year_range']
            },
            'lowest': {
                'country': min_country[0],
                'average_events': min_country[1]['average'],
                'total_events': min_country[1]['total'],
                'years_covered': min_country[1]['years_covered'],
                'year_range': min_country[1]['year_range']
            },
            'total_countries': len(country_averages),
            'search_time': search_time
        }
        
        return result
    
    def find_high_emitters(self, year: int, top_n: int = 10) -> List[Dict[str, Any]]:
        if not self.data:
            print("No data loaded. Please load data first.")
            return []
        
        start_time = time.time()
        
        year_records = [record for record in self.data if record.get('Year') == year]
        
        if not year_records:
            print(f"No records found for year {year}")
            return []
        
        sorted_records = self.quicksort(year_records, key='CO2_Emissions', reverse=True)
        
        top_emitters = sorted_records[:top_n]
        
        search_time = time.time() - start_time
        print(f"Found top {len(top_emitters)} CO2 emitters for {year} in {search_time:.4f} seconds")
        
        return top_emitters
    
    def quicksort(self, data: List[Dict[str, Any]], key: str, reverse: bool = False) -> List[Dict[str, Any]]:
        if len(data) <= 1:
            return data
        
        pivot = data[len(data) // 2]
        pivot_value = pivot.get(key, 0)
        
        left = []
        middle = []
        right = []
        
        for record in data:
            record_value = record.get(key, 0)
            
            if record_value < pivot_value:
                left.append(record)
            elif record_value == pivot_value:
                middle.append(record)
            else:
                right.append(record)
        
        if reverse:
            return (self.quicksort(right, key, reverse) + 
                   middle + 
                   self.quicksort(left, key, reverse))
        else:
            return (self.quicksort(left, key, reverse) + 
                   middle + 
                   self.quicksort(right, key, reverse))
    
    def sort_by_temp_anomaly(self, order: str = 'asc') -> List[Dict[str, Any]]:
        if not self.data:
            print("No data loaded. Please load data first.")
            return []
        
        start_time = time.time()
        
        reverse = (order.lower() == 'desc')
        sorted_data = self.quicksort(self.data.copy(), 'Temperature_Anomaly', reverse)
        
        sort_time = time.time() - start_time
        print(f"Sorted {len(sorted_data)} records by temperature anomaly ({order}) in {sort_time:.4f} seconds")
        
        return sorted_data
    
    def sort_by_gdp(self, year: int, order: str = 'desc') -> List[Dict[str, Any]]:
        if not self.data:
            print("No data loaded. Please load data first.")
            return []
        
        start_time = time.time()
        
        year_records = [record for record in self.data if record.get('Year') == year]
        
        if not year_records:
            print(f"No records found for year {year}")
            return []
        
        reverse = (order.lower() == 'desc')
        sorted_data = self.quicksort(year_records, 'GDP', reverse)
        
        sort_time = time.time() - start_time
        print(f"Sorted {len(sorted_data)} records by GDP ({order}) for {year} in {sort_time:.4f} seconds")
        
        return sorted_data
    
    def average_metrics(self, country: str) -> Dict[str, float]:
        if not self.data:
            print("No data loaded. Please load data first.")
            return {}
        
        start_time = time.time()
        
        country_records = self.search_by_country(country)
        
        if not country_records:
            print(f"No records found for country '{country}'")
            return {}
        
        metrics = {
            'CO2_Emissions': 0.0,
            'GDP': 0.0,
            'Temperature_Anomaly': 0.0,
            'Extreme_Weather_Events': 0.0,
            'Population': 0.0,
            'Forest_Area': 0.0,
            'Average_Temperature': 0.0
        }
        
        for record in country_records:
            for metric in metrics:
                metrics[metric] += record.get(metric, 0)
        
        count = len(country_records)
        averages = {metric: value / count for metric, value in metrics.items()}
        
        averages['record_count'] = count
        averages['year_range'] = f"{min(r.get('Year', 0) for r in country_records)}-{max(r.get('Year', 0) for r in country_records)}"
        
        calc_time = time.time() - start_time
        averages['calculation_time'] = calc_time
        
        return averages
    
    def print_table(self, records: List[Dict[str, Any]], max_rows: int = 20, 
                   columns: List[str] = None) -> None:
        if not records:
            print("No records to display")
            return
        
        if columns is None:
            columns = ['Country', 'Year', 'CO2_Emissions', 'GDP', 'Temperature_Anomaly', 'Extreme_Weather_Events']
        
        available_columns = [col for col in columns if col in records[0]]
        
        widths = {}
        for col in available_columns:
            widths[col] = max(
                len(col),
                max(len(str(record.get(col, ''))) for record in records[:max_rows])
            )
        
        print("\n" + "=" * 80)
        header = " | ".join(col.ljust(widths[col]) for col in available_columns)
        print(header)
        print("-" * len(header))
        
        for i, record in enumerate(records[:max_rows]):
            row_data = []
            
            for col in available_columns:
                value = record.get(col, '')
                
                if isinstance(value, float):
                    if abs(value) >= 1000000:
                        formatted = f"{value/1000000:.1f}M"
                    elif abs(value) >= 1000:
                        formatted = f"{value/1000:.1f}K"
                    else:
                        formatted = f"{value:.2f}"
                else:
                    formatted = str(value)
                
                row_data.append(formatted.ljust(widths[col]))
            
            print(" | ".join(row_data))
        
        if len(records) > max_rows:
            print(f"\n... showing {max_rows} of {len(records)} records")
        
        print("=" * 80 + "\n")
    
    def print_summary(self, stats: Dict[str, Any], title: str = "Analysis Summary") -> None:
        print(f"\n{'='*60}")
        print(f"{title}")
        print(f"{'='*60}")
        
        for key, value in stats.items():
            if isinstance(value, dict):
                print(f"\n{key.upper()}:")
                for sub_key, sub_value in value.items():
                    if isinstance(sub_value, float):
                        print(f"   {sub_key}: {sub_value:.4f}")
                    else:
                        print(f"   {sub_key}: {sub_value}")
            elif isinstance(value, float):
                print(f"{key}: {value:.4f}")
            else:
                print(f"{key}: {value}")
        
        print(f"{'='*60}\n")
    
    def get_dataset_overview(self) -> Dict[str, Any]:
        if not self.data:
            return {"error": "No data loaded"}
        
        countries = set(record.get('Country', '') for record in self.data)
        years = set(record.get('Year', 0) for record in self.data)
        
        total_co2 = sum(record.get('CO2_Emissions', 0) for record in self.data)
        avg_temp_anomaly = sum(record.get('Temperature_Anomaly', 0) for record in self.data) / len(self.data)
        total_extreme_events = sum(record.get('Extreme_Weather_Events', 0) for record in self.data)
        
        return {
            'total_records': len(self.data),
            'unique_countries': len(countries),
            'year_range': f"{min(years)}-{max(years)}" if years else "N/A",
            'total_co2_emissions': total_co2,
            'average_temperature_anomaly': avg_temp_anomaly,
            'total_extreme_events': total_extreme_events,
            'load_time': self.load_time
        }


def run_demo(analyzer):
    overview = analyzer.get_dataset_overview()
    analyzer.print_summary(overview, "Dataset Overview")
    
    print("Running Analysis Demonstrations:\n")
    
    print("1. SEARCH BY COUNTRY")
    print("-" * 30)
    country_results = analyzer.search_by_country("Country_1")
    if country_results:
        analyzer.print_table(country_results[:5], columns=['Country', 'Year', 'CO2_Emissions', 'GDP', 'Temperature_Anomaly'])
    
    print("\n2. SEARCH BY YEAR RANGE")
    print("-" * 30)
    year_results = analyzer.search_by_year_range(2000, 2020)
    if year_results:
        analyzer.print_table(year_results[:10])
    
    print("\n3. EXTREME WEATHER EVENTS ANALYSIS")
    print("-" * 40)
    extreme_stats = analyzer.find_extreme_events()
    if extreme_stats:
        analyzer.print_summary(extreme_stats, "Extreme Weather Events")
    
    print("\n4. TOP CO2 EMITTERS (2010)")
    print("-" * 30)
    high_emitters = analyzer.find_high_emitters(2010, 10)
    if high_emitters:
        analyzer.print_table(high_emitters, columns=['Country', 'Year', 'CO2_Emissions', 'GDP'])
    
    print("\n5. TEMPERATURE ANOMALY SORTING")
    print("-" * 35)
    temp_sorted = analyzer.sort_by_temp_anomaly('desc')
    if temp_sorted:
        analyzer.print_table(temp_sorted[:10], columns=['Country', 'Year', 'Temperature_Anomaly', 'Average_Temperature'])
    
    print("\n6. GDP SORTING (2015)")
    print("-" * 25)
    gdp_sorted = analyzer.sort_by_gdp(2015, 'desc')
    if gdp_sorted:
        analyzer.print_table(gdp_sorted[:10], columns=['Country', 'Year', 'GDP', 'CO2_Emissions'])
    
    print("\n7. AVERAGE METRICS ANALYSIS")
    print("-" * 30)
    if analyzer.data:
        sample_country = analyzer.data[0].get('Country', 'Unknown')
        avg_metrics = analyzer.average_metrics(sample_country)
        if avg_metrics:
            analyzer.print_summary(avg_metrics, f"Average Metrics for {sample_country}")
    
    print("Analysis Complete!")


def main():
    print("Climate Change Data Analysis System")
    print("=" * 50)
    
    analyzer = ClimateDataAnalyzer()
    
    possible_paths = [
        r"C:\Users\ASUS\Downloads\global_warming_dataset.csv"
    ]
    
    data_loaded = False
    
    for path in possible_paths:
        if os.path.exists(path):
            print(f"Found dataset at: {path}")
            if analyzer.load_data(path):
                data_loaded = True
                break
    
    if not data_loaded:
        print("Dataset not found. Please ensure the CSV file is available.")
        print("Expected locations:")
        for path in possible_paths:
            print(f"  - {path}")
        return
    
    run_demo(analyzer)
    
    print("\nPERFORMANCE NOTES:")
    print("- Data Loading: O(n) time complexity")
    print("- Searching: O(n) time complexity")
    print("- Sorting: O(n log n) time complexity")
    print("- Aggregation: O(n) time complexity")


if __name__ == "__main__":
    main()
